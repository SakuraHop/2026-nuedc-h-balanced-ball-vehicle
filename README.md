# 2026 电赛 H 题：车载平衡滚球运动控制系统

> 广东赛区省一等奖 | 广东石油化工学院

本仓库公开 2026 年全国大学生电子设计竞赛广东赛区 H 题“车载平衡滚球运动控制系统”的主控与视觉端源码，以及可复现的通信协议和工程说明。

## 系统概览

- **主控**：MSPM0 工程（Keil MDK），实现按键任务状态机、无刷电机控制、灰度循迹、IMU / 偏航反馈、OLED 和视觉串口通信。
- **视觉端**：MaixCAM2 + YOLO11，检测水管凹槽内钢球；提供 RTSP 图传、UDP 元数据和 USART4 反馈。
- **控制链路**：像素位置环 - 角度环 - 速度环 - 力矩环的串级控制；循迹侧采用灰度传感器与偏航角速度的 PD-PI 串级控制。
- **通信**：MCU 与 MaixCAM2 使用 115200-8N1 的 USART4，协议见 [`docs/uart4-protocol.md`](docs/uart4-protocol.md)。

```text
MaixCAM2 / YOLO11 ── USART4 ──> MSPM0 主控 ──> FOC 无刷电机 / 连杆摆杆
       │                                  │
       └──── RTSP + UDP 5005 ─────────────┴──> 场外监视端
```

## 参赛报告记录的整机结果

下列数值来自随工程提供的 2026 年设计报告，未由本仓库的静态检查重新执行：

| 项目 | 报告记录 |
| --- | --- |
| YOLO11 钢球检测与图传 | 640×480、60 fps；RTSP 满足题目图传要求 |
| 静态平衡 | 误差小于 ±0.2 cm |
| 动态平衡（10–40 cm/s） | 波动小于 ±0.94 cm |
| 原点回归 | 0.6–1.7 cm，均值 1.16 cm |
| USART4 | 115200、10 万帧误码率 0% |

## 目录

```text
firmware/                         MSPM0 Keil 工程源码
  empty.c                         主任务状态机
  empty.syscfg                    SysConfig 配置
  keil/                           Keil 项目与 BSP
vision/
  steel_ball_vision_rtsp_uart4.py MaixCAM2 YOLO11、RTSP、UDP、USART4 程序
  models/*.mud                    YOLO11 模型描述文件（不含大模型二进制）
docs/                             架构、串口、构建与限制说明
tools/verify_open_source_package.py  本地静态验证脚本
audit/                            打包差异、验证记录与回滚脚本
```

## 快速开始

### 1. 构建主控

1. 安装 Keil MDK 与对应的 TI MSPM0 SDK / SysConfig 工具。
2. 用 Keil 打开 [`firmware/keil/empty_LP_MSPM0G3519_nortos_keil.uvprojx`](firmware/keil/empty_LP_MSPM0G3519_nortos_keil.uvprojx)。
3. 核对目标芯片、SDK 路径和 [`firmware/empty.syscfg`](firmware/empty.syscfg) 是否与实际主板一致。
4. 重新生成 SysConfig 文件后编译、下载并完成电机方向、IMU、灰度和串口的实机标定。

### 2. 部署视觉端

1. 将 [`vision/steel_ball_vision_rtsp_uart4.py`](vision/steel_ball_vision_rtsp_uart4.py) 复制到 MaixCAM2。
2. 将 `vision/models/` 中的 `.mud` 文件，以及与该 `.mud` 同名引用的两个 `.axmodel` 文件复制到 MaixCAM2 的 `/root/model/`。
3. 配置 UART4：`TX=A21`、`RX=A22`，与 MCU 交叉连接并共地。
4. 在 MaixCAM2 上运行脚本；网络/热点由设备系统配置，源码不会保存 Wi-Fi 密码。

模型二进制、训练集、构建缓存和 Keil 编译产物没有提交；原因与获取方式见 [`docs/open-source-boundaries.md`](docs/open-source-boundaries.md)。

## 本地检查

```powershell
python tools/verify_open_source_package.py --source . --mode modified
```

该检查验证工程结构、MCU/视觉帧格式、Python 语法、模型描述、构建产物排除和常见凭据模式；它不是实车、FOC、模型精度或 RTSP 的硬件验收。

## 重要说明

- `firmware/` 中 Keil 项目文件名和目标层使用 `MSPM0G3519`；提供的设计报告中记录的最终选型为 `MSPM0G3219`。克隆后必须以实际焊接主板和 SysConfig 为准，不能直接把仓库产物视为可跨芯片下载的固件。
- 视觉脚本的像素坐标、置信度阈值、镜头安装方向、RTSP 网络和 PID 参数都需要按实际装车状态复核。
- 详见 [`docs/architecture.md`](docs/architecture.md)、[`docs/known-constraints.md`](docs/known-constraints.md) 和 [`docs/uart4-protocol.md`](docs/uart4-protocol.md)。

## 许可证

仓库内团队原创源码按 [MIT License](LICENSE) 发布。TI SDK / SysConfig、Keil、MaixPy、Ultralytics YOLO 等第三方组件仍分别适用其上游许可证。
