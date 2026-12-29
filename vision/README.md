# MaixCAM2 视觉端

`steel_ball_vision_rtsp_uart4.py` 使用 MaixPy 的 `nn.YOLO11` 进行钢球检测，并完成：

- 选择全画面中置信度最高的钢球；
- MaixCAM2 本地屏幕绘制检测框、置信度、当前 X 和 `UPDATE_X`；
- RTSP 图传与 UDP 5005 元数据；
- USART4 发送 12 字节反馈帧；
- 收到 `A3 B3 01 C3` 后，在 1 秒内锁存下一次采集起的首个有效 X，并持续回传 `UPDATE_X`。

## 模型文件

把以下三个文件置于 MaixCAM2 的 `/root/model/`：

```text
steel_ball_yolo11n_2026-07-30_final_640x480.mud
steel_ball_yolo11n_2026-07-30_final_640x480_npu.axmodel
steel_ball_yolo11n_2026-07-30_final_640x480_vnpu.axmodel
```

仓库只包含第一项 `.mud`，不包含两项 `.axmodel` 二进制。`models/steel_ball_yolo11n_2026-07-30_final_640x480.mud` 中的文件名必须与设备上的模型文件一致。

## 运行

```sh
python steel_ball_vision_rtsp_uart4.py
```

按[协议接线表](../docs/uart4-protocol.md)将相机 UART4 接到主控 UART1 并共地。网络由 MaixCAM2 系统预先配置；本公开版本不含热点密码或设备专用网络设置。
