<div align="center">

# 2026 电赛 H 题：车载平衡滚球运动控制系统

### Vehicle-Mounted Ball Balancing and Motion Control System

在移动底盘上完成钢球视觉定位、连杆摆杆平衡与路径循迹的协同控制。
**2026 年全国大学生电子设计竞赛广东赛区 · 省一等奖**

[项目概览](#项目概览) · [竞赛任务](#竞赛任务) · [项目功能](#项目功能) · [系统架构](#系统架构) · [技术方案](#技术方案) · [通信协议](#通信协议) · [硬件配置](#硬件配置) · [快速开始](#快速开始) · [工程资料](#工程资料) · [实物展示](#实物展示) · [项目成果](#项目成果)

<img src="media/photos/system-photo.jpg" alt="车载平衡滚球运动控制系统实物" width="760">

</div>

---

## 项目概览

本仓库公开 **2026 年全国大学生电子设计竞赛广东赛区 H 题「车载平衡滚球运动控制系统」** 的可公开工程资料：MSPM0 主控源码、MaixCAM2 视觉程序、YOLO11 模型描述、完整的 MCU—视觉端通信协议、赛题与设计报告，以及可复现的打包校验和回滚记录。

系统将透明水管、钢球和连杆摆杆集成到移动平台。视觉端实时输出钢球在图像中的横向位置；主控将位置误差转换为摆杆目标姿态，再经无刷电机驱动实现平衡；移动底盘同时利用灰度与惯性信息完成循迹和转向。核心不是单独把球稳住，而是在车辆运动、转弯和任务切换时维持钢球的受控状态。

| 组成 | 任务 | 对应公开内容 |
| --- | --- | --- |
| **MSPM0 主控** | 按键任务状态机、摆杆/电机控制、灰度循迹、惯性反馈、OLED 显示、视觉帧解析 | [`firmware/`](firmware/) |
| **MaixCAM2 视觉端** | YOLO11 检测、钢球中心坐标、RTSP 图传、UDP 状态广播、USART4 回传 | [`vision/`](vision/) |
| **控制与结构** | 车载水管、连杆摆杆、无刷执行机构、双电源与自制控制板 | [设计报告](docs/reports/design-report.pdf) |
| **工程复现** | 构建步骤、主机测试、通信约定、已知约束与回滚 | [`docs/`](docs/) · [`tools/`](tools/) · [`audit/`](audit/) |

---

## 竞赛任务

赛题要求在限定尺寸的车载机构上，对水管凹槽内的钢球进行平衡与位置控制，同时完成移动、循迹、转弯和图传等综合任务。原始任务条件和评分要求以仓库收录的 [H 题赛题文件](docs/competition/problem-statement.pdf) 为准。

| 任务维度 | 系统对应策略 |
| --- | --- |
| **视觉观测与图传** | MaixCAM2 使用 YOLO11 检测钢球；视觉端提供 RTSP 视频流和 UDP 元数据。 |
| **静态平衡** | 视觉位置误差经位置环转换为摆杆姿态目标，保持钢球在水管目标区域。 |
| **指定位置与回中** | 主控按任务状态调用不同目标位置；视觉帧中的 `CURRENT_X` 与 `UPDATE_X` 分别承载当前测量与目标更新。 |
| **直线与曲线路径运动** | 8 路灰度反馈用于黑线偏差估计，惯性角速度参与偏航稳定。 |
| **任务切换与人机交互** | 按键选择任务；OLED 显示当前状态；主控主动以 4 字节命令请求视觉数据。 |

> 赛题原文、图示、边界尺寸和评分细则见 [`docs/competition/problem-statement.pdf`](docs/competition/problem-statement.pdf)。README 只描述工程实现，不替代赛题文件。

---

## 项目功能

| 功能 | 实现说明 | 源码入口 |
| --- | --- | --- |
| 任务状态机 | 按键选题、确认与任务分支；不同任务触发对应的平衡、循迹或视觉请求流程。 | [`firmware/empty.c`](firmware/empty.c) · [`bsp/key/key.c`](firmware/keil/bsp/key/key.c) |
| 钢球视觉反馈 | 解析 12 字节回包，恢复小端序 `CURRENT_X`、`UPDATE_X` 和检测标志。 | [`bsp/vision/vision.c`](firmware/keil/bsp/vision/vision.c) |
| 摆杆平衡控制 | 钢球位置 PID 与摆杆角度控制组合，形成位置—姿态控制链路。 | [`bsp/jy61p/jy61p.c`](firmware/keil/bsp/jy61p/jy61p.c) |
| 无刷执行机构 | 无刷电机控制接口与速度/力矩相关控制参数。 | [`bsp/bldc/bldc.c`](firmware/keil/bsp/bldc/bldc.c) |
| 灰度循迹 | 采集 8 路灰度值、估算偏差、输出循迹控制量，并处理丢线状态。 | [`bsp/gray/gray.c`](firmware/keil/bsp/gray/gray.c) |
| IMU / 偏航反馈 | 解析陀螺仪数据，提供角度与角速度 PID 环节。 | [`bsp/imu/imu.c`](firmware/keil/bsp/imu/imu.c) · [`bsp/jy61p/jy61p.c`](firmware/keil/bsp/jy61p/jy61p.c) |
| 状态显示 | I²C OLED 初始化、显示刷新及方向设置。 | [`bsp/oled/oled.c`](firmware/keil/bsp/oled/oled.c) |
| RTSP + UDP 图传 | 摄像头画面输出、检测结果叠加及 UDP 广播状态。 | [`vision/steel_ball_vision_rtsp_uart4.py`](vision/steel_ball_vision_rtsp_uart4.py) |
| MCU—视觉端链路 | 主控 UART1 连接相机 UART4，115200-8N1，持续接收 12 字节反馈帧。 | [`docs/uart4-protocol.md`](docs/uart4-protocol.md) |

---

## 系统架构

```mermaid
flowchart LR
    subgraph Car[车载机构]
        Ball[钢球 / 水管凹槽]
        Link[连杆摆杆]
        Motor[无刷电机与驱动]
        Gray[8 路灰度]
        IMU[IMU / 姿态传感器]
    end

    Cam[MaixCAM2 + YOLO11]
    Host[上位机 / 场外显示]
    MCU[MSPM0 主控]
    Display[OLED / 按键]

    Ball --> Cam
    Cam -->|USART4 12B 位置帧| MCU
    MCU -->|4B 请求帧| Cam
    Cam -->|RTSP + UDP| Host
    Gray --> MCU
    IMU --> MCU
    Display <--> MCU
    MCU --> Motor --> Link --> Ball
```

控制和通信链路如下：

```text
钢球图像 → YOLO11 目标中心 → CURRENT_X → 钢球位置环 → 摆杆姿态目标
                                              ↓
                              角度/速度/执行机构控制 → 无刷电机 → 连杆摆杆

灰度阵列 → 路径偏差 ─┐
IMU 角速度 → 偏航反馈 ├→ 底盘循迹/转向控制 → 车辆运动
任务按键 / OLED ─────┘
```

---

## 技术方案

### 1. 主控任务调度与状态切换

主控入口 [`firmware/empty.c`](firmware/empty.c) 在初始化 OLED、按键和底层模块后，根据 `task` 进入不同任务分支。任务流程中会组合调用平衡、循迹、视觉请求和状态复位逻辑，因此工程调试应先确认任务编号、按键电平和每个任务的初始状态，再调整 PID 参数。

```text
上电初始化 → 按键选择 / 确认 → 任务状态机
                                  ├─ 平衡定位
                                  ├─ 灰度循迹
                                  ├─ 视觉请求与目标更新
                                  └─ 结束 / 状态复位
```

### 2. 钢球位置—摆杆姿态协同控制

设计报告给出的控制思路为 **像素位置环 → 角度环 → 速度环 → 力矩环** 的串级结构。公开代码中，`vision_x` 由主控 UART1 解析相机 UART4 发出的帧得到。[`bsp/jy61p/jy61p.c`](firmware/keil/bsp/jy61p/jy61p.c) 中的 `PID_ball_x()` 将钢球位置误差转换为 `ball_angle`，再由 `PID_roll_angle()` 生成驱动侧控制量。

这样分层的目的，是把“钢球偏离目标”的慢变量与“摆杆姿态 / 电机响应”的快变量分开调节：

1. 视觉端测得钢球当前横坐标；
2. 位置环给出摆杆姿态修正量；
3. 姿态环融合俯仰角与运动补偿；
4. 无刷执行机构输出驱动力矩，改变摆杆姿态；
5. 钢球运动后回到下一次视觉观测，闭合反馈。

> 该闭环关系来自代码和设计报告的交叉整理；静态校验只验证协议与源码结构，整机动态性能仍需在实际硬件上复测。

### 3. 基于 YOLO11 的钢球检测与视频回传

视觉程序 [`steel_ball_vision_rtsp_uart4.py`](vision/steel_ball_vision_rtsp_uart4.py) 使用 YOLO11 模型描述文件 [`vision/models/`](vision/models/) 完成目标检测。本机屏幕显示标注后的检测画面，RTSP 推送相机视频，UDP 广播元数据，UART4 持续发送检测帧。

视觉回传不在这里做平滑或二次滤波：程序将当前帧横坐标作为 `CURRENT_X` 发送，并保留 `UPDATE_X` 与检测标志字段。这种约定使主控可以明确区分“测量结果”“目标更新”和“未检测到目标”。

### 4. 灰度循迹与惯性辅助偏航

[`bsp/gray/gray.c`](firmware/keil/bsp/gray/gray.c) 读取 8 路灰度输入，按有效传感器位置计算路径偏差；当所有灰度输入失效时保留上一偏差并设置丢线状态。IMU 模块提供角度/角速度信息，任务代码通过 `gray_yaw_omega_flag` 等状态衔接循迹与转向过程。

这种设计将“黑线几何误差”和“车体瞬时角速度”分开处理：灰度通道负责位置回正，惯性通道抑制转弯时的偏航过冲。

### 5. 自制控制板与供电集成

设计报告展示了主控板与集成接口板的三维图，板上集成 MCU、显示/按键接口、传感器接口、电机接口、USB-C / 电源与扩展连接。软件仓库保留与主控和视觉链路直接相关的源码；原理图、PCB 源工程和可制造文件未包含在本次公开包中。

---

## 通信协议

当前工程以 **115200-8N1** 连接主控 **UART1** 与 MaixCAM2 **UART4**。主控 `PA8/TX` 接相机 `A22/RX`，`PA9/RX` 接 `A21/TX`，两端共地。主控 UART4 用于无刷驱动。相机持续回传检测结果，只有确认菜单 5 时才请求锁定新目标。

### 主控 → 视觉端：4 字节采集请求

```text
A3 B3 01 C3
```

### 视觉端 → 主控：12 字节检测回包

```text
A3 B3 | CURRENT_X_L CURRENT_X_H | UPDATE_X_L UPDATE_X_H | FLAG | 00 00 00 00 | C3
```

| 字段 | 长度 | 含义 |
| --- | ---: | --- |
| `A3 B3` | 2 B | 帧头 |
| `CURRENT_X` | 2 B，小端序 | 当前帧中钢球横坐标 |
| `UPDATE_X` | 2 B，小端序 | 目标横坐标更新字段 |
| `FLAG` | 1 B | `1`：检测到钢球；`0`：未检测到 |
| 保留字段 | 4 B | 固定为 `00` |
| `C3` | 1 B | 帧尾 |

完整字段定义、主控解析与视觉端构帧位置见 [`docs/uart4-protocol.md`](docs/uart4-protocol.md)。

---

## 完整任务流程

```mermaid
flowchart TD
    A[上电] --> B[初始化 MSPM0 外设、OLED、传感器]
    B --> C[按键选择任务]
    C --> D{确认菜单 5?}
    D -->|是| E[请求锁定当前钢球 X]
    E --> F{1 秒内收到匹配的有效帧?}
    F -->|否| G[保持停车]
    G --> C
    F -->|是| H[使用锁存目标]
    D -->|否| I[按菜单设置控制目标]
    H --> J[定时采样与控制]
    I --> J
    J --> K{检测有效?}
    K -->|是| L[按任务更新位置修正量]
    K -->|否| M[清零位置修正量]
    L --> N[更新姿态与底盘输出]
    M --> N
    N --> O{任务结束或再次确认?}
    O -->|否| J
    O -->|是| C
```

---

## 硬件配置

| 模块 | 公开资料中的信息 | 作用 |
| --- | --- | --- |
| 主控 MCU | 设计报告记录为 **MSPM0G3219**；当前 Keil 工程目标文件名为 **MSPM0G3519** | 任务调度、外设、控制与通信 |
| 视觉计算单元 | MaixCAM2 + YOLO11 | 钢球检测、RTSP 图传、UART4 回传 |
| 执行机构 | 无刷电机、连杆摆杆 | 改变水管姿态，调节钢球位置 |
| 路径感知 | 8 路灰度传感器 | 黑线位置误差与循迹 |
| 姿态感知 | IMU / 陀螺仪模块 | 摆杆角度、角速度与偏航反馈 |
| 显示与输入 | I²C OLED、按键 | 任务选择与运行状态显示 |
| 供电与接口 | 双电源 / 自制控制板与接口板 | 为主控、传感、执行与扩展接口供电 |

> **芯片型号注意：** 仓库中的 Keil 工程、启动文件和链接脚本指向 `MSPM0G3519`，而设计报告的最终选型文字为 `MSPM0G3219`。两者不应混用；烧录前必须按实际焊接主板重建 SysConfig、启动文件、链接配置和 SDK 目标。

---

## 仓库结构

```text
2026-nuedc-h-balanced-ball-vehicle/
├─ firmware/                              # MSPM0 主控源码与 Keil 工程
│  ├─ empty.c                             # 主任务状态机
│  ├─ empty.syscfg                        # SysConfig 配置
│  └─ keil/
│     ├─ bsp/                              # bldc / gray / imu / jy61p / key / oled / vision
│     └─ empty_LP_MSPM0G3519_nortos_keil.uvprojx
├─ vision/
│  ├─ steel_ball_vision_rtsp_uart4.py     # YOLO11、RTSP、UDP、UART4
│  └─ models/*.mud                         # 模型描述文件（不含大模型二进制）
├─ docs/
│  ├─ competition/problem-statement.pdf    # H 题赛题原文
│  ├─ reports/design-report.pdf            # 参赛设计报告
│  ├─ BUILD.md                             # 构建与装车复现说明
│  ├─ uart4-protocol.md                    # 通信字段定义
│  └─ known-constraints.md                 # 已知约束
├─ media/
│  ├─ demo-overhead.mp4                    # MaixCAM2 俯视实测视频
│  ├─ photos/system-photo.jpg              # 实物图
│  ├─ renders/system-3d.jpg                # 结构三维图
│  └─ pcb/                                 # 控制板 / 接口板三维图
├─ tests/                                  # 主机回归测试与模拟外设
├─ tools/build_keil.py                     # Keil 全量构建
├─ tools/verify_open_source_package.py     # 静态检查
└─ audit/                                  # 差异、验证和回滚证据
```

---

## 快速开始

### 1. 获取工程

```bash
git clone https://github.com/SakuraHop/2026-nuedc-h-balanced-ball-vehicle.git
cd 2026-nuedc-h-balanced-ball-vehicle
```

### 2. 主控端：Keil 工程

按[构建说明](docs/BUILD.md)安装 Keil MDK、芯片支持包和 MSPM0 SDK。在 Windows 下从仓库根目录运行以下命令，或直接打开 [Keil 工程](firmware/keil/empty_LP_MSPM0G3519_nortos_keil.uvprojx) 执行 Rebuild。

```powershell
python tools/build_keil.py
```

脚本将编译日志和固件输出到 `.audit/keil/`。当前编译目标为 **MSPM0G3519**。烧录前请先核对上文的 **G3219 / G3519 型号差异**、时钟、串口与 GPIO 映射。

### 3. 视觉端：MaixCAM2

1. 将 [`vision/steel_ball_vision_rtsp_uart4.py`](vision/steel_ball_vision_rtsp_uart4.py) 复制到 MaixCAM2。
2. 将 `.mud` 描述文件和其引用的模型二进制一并部署到设备模型目录。二进制模型不在仓库中，请按 [`vision/README.md`](vision/README.md) 的约定自行准备。
3. 按[接线说明](docs/uart4-protocol.md)连接相机 UART4 与主控 UART1。
4. 根据实际镜头方向、网络、串口设备名与安装高度修改设备侧配置；项目源码不保存 Wi-Fi 密码或访问令牌。
5. 运行脚本，确认 RTSP 画面、UDP 状态和 `A3 B3 01 C3` 请求—12 字节回包链路正常。

### 4. 验证发布包与控制逻辑

在仓库根目录运行以下命令。第二条需要能生成本机程序的 GCC，测试直接使用视觉端构帧函数与固件控制代码。

```powershell
python tools/verify_open_source_package.py --source . --mode modified
python -B -m unittest discover -s tests -v
```

静态检查覆盖文件结构、协议定义、Python 语法、公开材料和常见凭据模式。主机测试覆盖分帧、目标锁存、传感器失效和任务切换。各菜单的行为及恢复逻辑见[系统架构](docs/architecture.md)，实车联调步骤见[构建说明](docs/BUILD.md)。

---

## 工程资料

| 文件 | 内容 |
| --- | --- |
| [H 题赛题原文](docs/competition/problem-statement.pdf) | 任务背景、场地、尺寸、要求和评分细则。 |
| [参赛设计报告](docs/reports/design-report.pdf) | 系统方案、控制策略、结构/PCB 图和报告中的实测结果。 |
| [系统架构](docs/architecture.md) | 软件与硬件模块职责。 |
| [UART4 协议](docs/uart4-protocol.md) | 帧格式、端序和字段语义。 |
| [构建与装车说明](docs/BUILD.md) | Keil、MaixCAM2、标定与联调步骤。 |
| [已知约束](docs/known-constraints.md) | 代码、芯片、模型和硬件复现实情。 |
| [公开边界](docs/open-source-boundaries.md) | 已公开内容与未公开内容的范围。 |
| [验证与回滚记录](audit/VERIFICATION.txt) | 基线、发布包校验、远端推送和回滚证据。 |

---

## 实物展示

<table>
<tr>
<td width="50%" align="center"><b>整机实物</b><br><img src="media/photos/system-photo.jpg" alt="车载平衡滚球系统实物" width="100%"></td>
<td width="50%" align="center"><b>结构三维设计</b><br><img src="media/renders/system-3d.jpg" alt="车载平衡滚球系统三维结构" width="100%"></td>
</tr>
<tr>
<td width="50%" align="center"><b>主控板三维图</b><br><img src="media/pcb/main-control-board-3d.jpg" alt="主控板三维图" width="100%"></td>
<td width="50%" align="center"><b>控制与接口板三维图</b><br><img src="media/pcb/integrated-interface-board-3d.jpg" alt="控制与接口板三维图" width="100%"></td>
</tr>
</table>

图片来自随仓库提供的参赛设计报告；原始说明和完整图文见 [设计报告 PDF](docs/reports/design-report.pdf)。

### 实测视频

车载平衡滚球俯视实测录像（57 秒，支持页面内直接播放；原文件见 [`media/demo-overhead.mp4`](media/demo-overhead.mp4)）：

https://github.com/user-attachments/assets/c980ae4f-9108-45bd-bf75-46e8ce2ffc9d

---

## 项目成果

- **竞赛成绩：** 2026 年全国大学生电子设计竞赛广东赛区 **省一等奖**。
- **报告记录的视觉与图传：** YOLO11 检测分辨率为 640×480、60 fps，RTSP 图传满足报告中记载的赛题要求。
- **报告记录的静态平衡：** 钢球位置误差小于 **±0.2 cm**。
- **报告记录的动态平衡：** 在 10–40 cm/s 条件下，钢球波动小于 **±0.94 cm**。
- **报告记录的原点回归：** 误差范围 0.6–1.7 cm，均值 **1.16 cm**。
- **报告记录的通信链路：** USART4 为 115200，报告记载 10 万帧误码率为 0%。

> 上述性能数据均摘自 [参赛设计报告](docs/reports/design-report.pdf)，本仓库的自动化静态检查未对实车性能重新执行验证。

---

## 致谢

感谢赛事组委会、指导教师和团队成员。本仓库按 MIT License 公开团队原创源码；TI SDK / SysConfig、Keil、MaixPy、Ultralytics YOLO 等第三方组件仍分别适用其上游许可证。
