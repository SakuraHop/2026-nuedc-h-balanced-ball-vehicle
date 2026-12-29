# MSPM0 UART1 与 MaixCAM2 UART4 协议

- 参数：`115200` baud，`8N1`，无硬件流控。
- 主控 `PA8 / UART1_TX` 接 MaixCAM2 `A22 / UART4_RX`，主控 `PA9 / UART1_RX` 接 MaixCAM2 `A21 / UART4_TX`，两端共地。引脚取自 `firmware/ti_msp_dl_config.h`。主控的 UART4 用于无刷驱动。

## 锁存时序

相机持续推送检测帧。只有菜单 5 要求更新目标。相机在收到请求后，从下一次采集开始，在 1 秒内锁存首个有效 X，并在后续帧中保持该值。超时保留原锁存值。合法坐标范围为 0 到 639，X=0 也可以是有效目标。

主控发起请求时丢弃尚未拼完的旧帧，等待指令字节排入串口。在 1 秒窗口内收到 `FLAG=1` 且 `CURRENT_X=UPDATE_X` 的新帧后才允许启动底盘。帧尾、范围、标志或保留位不符时不接受该帧。超时后底盘保持停止，重新确认菜单 5 可再次请求。

协议没有请求序号、独立确认位或校验和。当旧锁存值恰好等于当前位置时，主控无法仅凭这一帧证明相机已收到本次请求。识别丢失和 100 ms 无有效反馈时的位置环处理见[控制结构](architecture.md)。

## MCU → MaixCAM2：目标更新请求

```text
A3 B3 01 C3
```

`01` 表示请求视觉端将收到请求后的当前有效检测帧中心 X 锁存为 `UPDATE_X`。

## MaixCAM2 → MCU：持续反馈帧

```text
A3 B3 CURRENT_X_L CURRENT_X_H UPDATE_X_L UPDATE_X_H FLAG 00 00 00 00 C3
```

| 字节 | 字段 | 编码 |
| --- | --- | --- |
| 0–1 | 头 | `A3 B3` |
| 2–3 | `CURRENT_X` | 无符号 16 位小端；当前钢球中心像素 X |
| 4–5 | `UPDATE_X` | 无符号 16 位小端；命令触发后锁定的当前帧 X，初始为 0 |
| 6 | `FLAG` | `0` 未检测；`1` 检测有效 |
| 7–10 | 保留 | 固定为 `00` |
| 11 | 尾 | `C3` |

示例：`CURRENT_X=321`、`UPDATE_X=318`、检测有效时：

```text
A3 B3 41 01 3E 01 01 00 00 00 00 C3
```

主控实现见 `firmware/keil/bsp/vision/vision.c`；视觉端实现见 `vision/steel_ball_vision_rtsp_uart4.py`。
