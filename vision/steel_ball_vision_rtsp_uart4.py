"""MaixCAM2钢球检测、RTSP图传、UDP元数据和USART4发送程序。

功能：
    - YOLO11检测全画面中置信度最高的钢球
    - 在MaixCAM2本地屏幕显示检测框、置信度、当前X和UPDATE_X
    - 保留RTSP图传和UDP 5005像素坐标元数据
    - USART4持续发送当前钢球像素X，范围0～639
    - 收到主机完整命令帧后，采集稳定位置并在“目标更新值”字段回发一次

MCU -> MaixCAM2，4字节命令帧：
    A3 B3 01 C3

MaixCAM2 -> MCU，12字节小端数据帧：
    A3 B3 CURRENT_X_L CURRENT_X_H UPDATE_X_L UPDATE_X_H FLAG 00 00 00 00 C3

三个有效数据：
    CURRENT_X：当前帧钢球中心像素X
    UPDATE_X：第6问目标更新值；首次锁定前为0，锁定后持续发送该值
    FLAG：0表示未检测到钢球，1表示检测到钢球

收到完整A3 B3 01 C3后，直接使用当前检测帧的钢球X作为UPDATE_X。
UPDATE_X持续保持锁定值，直到下一次命令使用新的当前帧X替换。

接线：
    MCU TX -> MaixCAM2 A22 / UART4_RX
    MCU RX -> MaixCAM2 A21 / UART4_TX
    MCU GND -> MaixCAM2 GND

串口参数：115200, 8N1，无硬件流控。
"""

import socket
import time

from maix import app, camera, display, err, image, nn, pinmap, rtsp, uart


MODEL_PATH = "/root/model/steel_ball_yolo11n_2026-07-30_final_640x480.mud"
CONF_THRESHOLD = 0.60
IOU_THRESHOLD = 0.45
CAMERA_FPS = 60

VISION_UDP_HOST = "255.255.255.255"
VISION_UDP_PORT = 5005
VISION_UDP_EVERY_N_FRAMES = 1

UART_DEVICE = "/dev/ttyS4"
UART_BAUDRATE = 115200
UART_TX_PIN = "A21"
UART_RX_PIN = "A22"

HEADER1 = 0xA3
HEADER2 = 0xB3
FOOTER = 0xC3

VISION_FLAG_LOST = 0
VISION_FLAG_DETECTED = 1

CAPTURE_COMMAND = 0x01
CAPTURE_REQUEST_FRAME = bytes((HEADER1, HEADER2, CAPTURE_COMMAND, FOOTER))
CAPTURE_TIMEOUT_SEC = 1.0
UART_RX_BUFFER_LIMIT = 64

UART_DEBUG = True
UART_DEBUG_EVERY_N_FRAMES = 30


def init_uart4():
    """配置 MaixCAM2 USART4 引脚并打开串口。"""
    err.check_raise(
        pinmap.set_pin_function(UART_TX_PIN, "UART4_TX"),
        "设置 USART4 TX 引脚失败",
    )
    err.check_raise(
        pinmap.set_pin_function(UART_RX_PIN, "UART4_RX"),
        "设置 USART4 RX 引脚失败",
    )

    uart4 = uart.UART(UART_DEVICE, UART_BAUDRATE)
    return uart4


def build_vision_frame(current_x, target_update_x, vision_flag):
    """构造兼容主机现有解析程序的12字节数据帧。"""
    current_x = max(0, min(int(current_x), 0xFFFF))
    target_update_x = max(0, min(int(target_update_x), 0xFFFF))
    vision_flag = VISION_FLAG_DETECTED if vision_flag else VISION_FLAG_LOST

    return bytes((
        HEADER1,
        HEADER2,
        current_x & 0xFF,
        (current_x >> 8) & 0xFF,
        target_update_x & 0xFF,
        (target_update_x >> 8) & 0xFF,
        vision_flag,
        0x00,
        0x00,
        0x00,
        0x00,
        FOOTER,
    ))


def format_hex(data):
    """把二进制数据格式化为便于串口调试的十六进制字符串。"""
    return " ".join("{:02X}".format(value) for value in bytes(data))


def send_vision_data(
    uart4,
    current_x,
    target_update_x,
    detected,
    debug_label=None,
):
    """发送当前钢球X、第6问目标更新值和检测标志。"""
    frame = build_vision_frame(
        current_x,
        target_update_x,
        detected,
    )
    uart4.write(frame)

    if UART_DEBUG and debug_label is not None:
        print(
            "UART4 TX {}: {} | current_x={} update_x={} flag={}".format(
                debug_label,
                format_hex(frame),
                int(current_x),
                int(target_update_x),
                VISION_FLAG_DETECTED if detected else VISION_FLAG_LOST,
            ),
            flush=True,
        )

    return frame


def poll_capture_request(uart4, rx_buffer):
    """非阻塞解析主机发送的A3 B3 01 C3命令帧。"""
    try:
        data = uart4.read()
    except Exception:
        return False

    if data:
        received_bytes = bytes(data)
        rx_buffer.extend(received_bytes)
        if UART_DEBUG:
            print(
                "UART4 RX RAW: {}".format(format_hex(received_bytes)),
                flush=True,
            )

    if len(rx_buffer) > UART_RX_BUFFER_LIMIT:
        del rx_buffer[:-UART_RX_BUFFER_LIMIT]

    request_received = False
    frame_length = len(CAPTURE_REQUEST_FRAME)

    while len(rx_buffer) >= frame_length:
        frame_index = rx_buffer.find(CAPTURE_REQUEST_FRAME)

        if frame_index < 0:
            keep_count = min(len(rx_buffer), frame_length - 1)
            if keep_count > 0:
                del rx_buffer[:-keep_count]
            else:
                rx_buffer.clear()
            break

        if frame_index > 0:
            del rx_buffer[:frame_index]

        if len(rx_buffer) < frame_length:
            break

        del rx_buffer[:frame_length]
        request_received = True

        if UART_DEBUG:
            print(
                "UART4 RX CMD: A3 B3 01 C3 | target update request received",
                flush=True,
            )

    return request_received


def find_best_object(objects):
    """返回整个画面中置信度最高的目标；没有目标时返回None。"""
    best_obj = None
    best_score = -1.0

    for obj in objects:
        if obj.score > best_score:
            best_obj = obj
            best_score = obj.score

    return best_obj


def send_x_metadata(sock, sequence, now, best_obj, center_x, fps):
    """按原HB2结构发送钢球像素X；已取消的管槽字段全部置零。"""
    valid = best_obj is not None

    if valid:
        box_x = int(best_obj.x)
        box_y = int(best_obj.y)
        box_w = int(best_obj.w)
        box_h = int(best_obj.h)
        center_y = int(best_obj.y + best_obj.h // 2)
        pixel_x = float(center_x)
        score = float(best_obj.score)
        mode = "pixel_x"
    else:
        box_x = box_y = box_w = box_h = 0
        center_x = center_y = 0
        pixel_x = float("nan")
        score = 0.0
        mode = "pixel_x_lost"

    packet = (
        "HB2|{}|{}|{}|{}|{}|{}|{}|{}|{}|0.00|nan|0|0|{}|{}|"
        "{:.3f}|{:.1f}|{}|0.0|0.0|0.0|0.0|0.0"
    ).format(
        sequence,
        int(now * 1000) & 0xFFFFFFFF,
        int(valid),
        int(valid),
        box_x,
        box_y,
        box_w,
        box_h,
        "nan" if not valid else "{:.2f}".format(pixel_x),
        int(center_x),
        int(center_y),
        score,
        fps,
        mode,
    )

    try:
        sock.sendto(
            packet.encode("ascii"),
            (VISION_UDP_HOST, VISION_UDP_PORT),
        )
    except OSError:
        pass


def main():
    detector = nn.YOLO11(model=MODEL_PATH, dual_buff=False)
    frame_width = detector.input_width()
    frame_height = detector.input_height()

    if frame_width != 640 or frame_height != 480:
        raise RuntimeError("YOLO模型输入尺寸必须为640x480")

    stream_cam = camera.Camera(
        frame_width,
        frame_height,
        image.Format.FMT_YVU420SP,
        fps=CAMERA_FPS,
    )
    detect_cam = stream_cam.add_channel(
        frame_width,
        frame_height,
        detector.input_format(),
    )

    rtsp_server = rtsp.Rtsp()
    rtsp_server.bind_camera(stream_cam)
    rtsp_server.start()

    metadata_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    metadata_socket.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    metadata_socket.setblocking(False)

    disp = display.Display()
    uart4 = init_uart4()

    frame_index = 0
    metadata_sequence = 0
    fps_last = time.perf_counter()
    fps_frames = 0
    fps = 0.0

    uart_rx_buffer = bytearray()
    capture_pending = False
    capture_deadline = 0.0
    locked_update_x = 0
    # 本地屏幕显示检测画面、检测框、置信度、当前X和UPDATE_X。

    try:
        while not app.need_exit():
            img = detect_cam.read()
            now = time.perf_counter()
            frame_index += 1
            fps_frames += 1

            if poll_capture_request(uart4, uart_rx_buffer):
                if not capture_pending:
                    capture_pending = True
                    capture_deadline = now + CAPTURE_TIMEOUT_SEC


            if now - fps_last >= 0.5:
                fps = fps_frames / (now - fps_last)
                fps_frames = 0
                fps_last = now
                print("FPS: {:.1f}".format(fps), flush=True)

            objects = detector.detect(
                img,
                conf_th=CONF_THRESHOLD,
                iou_th=IOU_THRESHOLD,
            )
            best_obj = find_best_object(objects)

            if best_obj is not None:
                center_x = best_obj.x + best_obj.w // 2
                center_x = max(0, min(center_x, frame_width - 1))
                target_updated_this_frame = False
                if capture_pending:
                    locked_update_x = center_x
                    capture_pending = False
                    target_updated_this_frame = True

                if target_updated_this_frame:
                    debug_label = "UPDATE"
                elif frame_index % UART_DEBUG_EVERY_N_FRAMES == 0:
                    debug_label = "NORMAL"
                else:
                    debug_label = None

                send_vision_data(
                    uart4,
                    center_x,
                    locked_update_x,
                    True,
                    debug_label,
                )

                label = detector.labels[best_obj.class_id]
                img.draw_rect(
                    best_obj.x,
                    best_obj.y,
                    best_obj.w,
                    best_obj.h,
                    color=image.COLOR_RED,
                )
                img.draw_string(
                    best_obj.x,
                    max(0, best_obj.y - 20),
                    "{} {:.2f} X={}".format(
                        label,
                        best_obj.score,
                        center_x,
                    ),
                    color=image.COLOR_RED,
                )
                img.draw_string(
                    4,
                    4,
                    "X={} UPDATE_X={} FLAG=1".format(
                        center_x,
                        locked_update_x,
                    ),
                    color=image.COLOR_RED,
                )
            else:
                center_x = 0
                debug_label = None
                if frame_index % UART_DEBUG_EVERY_N_FRAMES == 0:
                    debug_label = "LOST"
                send_vision_data(
                    uart4,
                    0,
                    locked_update_x,
                    False,
                    debug_label,
                )
                img.draw_string(
                    4,
                    4,
                    "BALL LOST UPDATE_X={} FLAG=0".format(
                        locked_update_x,
                    ),
                    color=image.COLOR_RED,
                )

            if capture_pending and now >= capture_deadline:
                capture_pending = False
                if UART_DEBUG:
                    print(
                        "UART4 UPDATE TIMEOUT: no ball detected within 1.0s",
                        flush=True,
                    )

            if frame_index % VISION_UDP_EVERY_N_FRAMES == 0:
                send_x_metadata(
                    metadata_socket,
                    metadata_sequence,
                    now,
                    best_obj,
                    center_x,
                    fps,
                )
                metadata_sequence = (metadata_sequence + 1) & 0x7FFFFFFF

            disp.show(img)

    finally:
        metadata_socket.close()
        rtsp_server.stop()



if __name__ == "__main__":
    main()
