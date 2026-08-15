# MCU 与 MaixCAM2 USART4 协议

- 参数：`115200` baud，`8N1`，无硬件流控。
- 接线：MCU TX → MaixCAM2 `A22 / UART4_RX`；MCU RX ← MaixCAM2 `A21 / UART4_TX`；两端必须共地。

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
