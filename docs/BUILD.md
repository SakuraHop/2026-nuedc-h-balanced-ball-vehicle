# 构建、装车与联调说明

本页给出从仓库源码到实车联调的最小顺序。它不替代电机限位、急停、供电检查和现场安全操作；任何 PID 数值、镜头安装坐标和接口电平都必须以当前硬件为准。

## 0. 先确认硬件版本

| 检查项 | 必须确认的内容 |
| --- | --- |
| MCU 型号 | 设计报告写为 `MSPM0G3219`；当前 Keil 工程文件名、启动文件和链接脚本为 `MSPM0G3519`。二者不能直接混用。 |
| SDK / SysConfig | 版本、芯片目标、时钟、GPIO、UART 和生成文件必须与实际 PCB 匹配。 |
| 电机与驱动 | 电机转向、零点、机械限位、执行器供电和驱动接口先独立确认。 |
| 传感器 | 灰度阈值、IMU 零偏和安装方向在上车前标定。 |
| 视觉 | 镜头朝向、有效画面、模型位置、UART4 设备与 A21/A22 接线一致。 |

## 1. 构建主控端

已在 Windows 上用 Keil MDK 5.43、Arm Compiler 6.24、`TexasInstruments.MSPM0GX51X_DFP` 1.0.0 和 MSPM0 SDK 2.10.00.04 全量编译并链接 `MSPM0G3519` 目标，结果为 0 个错误、0 个警告。

### 命令行构建

若仓库路径包含中文，建议用脚本构建，避免 µVision 打开工程时退出。安装上述工具后，在仓库根目录用 Python 3 运行。若安装位置不同，用第二条命令指定实际路径。

```powershell
python tools/build_keil.py
python tools/build_keil.py --sdk "C:\ti\mspm0_sdk_2_10_00_04" --uv4 "C:\Keil_v5\UV4\UV4.exe"
```

脚本默认从 `PATH` 或 `%LOCALAPPDATA%\Keil_v5\UV4` 查找 `UV4.exe`。SDK 默认目录见下文。脚本把当前固件复制到临时目录，仅在副本中替换 SDK 路径，然后调用 µVision 全量重建。请让 Windows 的 `TEMP` 指向可写的英文路径。成功后，`.audit/keil/` 中会有 HEX、AXF、MAP 和 `build.log`。失败时保留上一次成功的产物。

### 在 µVision 中构建

工程默认采用以下相对目录布局。使用其他布局时，可以选用上面的命令行参数，或在 µVision 的 **C/C++ → Include Paths** 和 **Linker → Misc Controls** 中同时修改 SDK 路径。

```text
workspace/
├─ projects/2026-nuedc-h-balanced-ball-vehicle/firmware/keil/
└─ sdk/mspm0-sdk/mspm0_sdk_2_10_00_04/
```

打开 `firmware/keil/empty_LP_MSPM0G3519_nortos_keil.uvprojx`，执行 **Rebuild**。工程直接使用已提交的 `firmware/ti_msp_dl_config.c` 和 `.h`，产物写入 `firmware/keil/Objects/`。修改 `firmware/empty.syscfg` 后，需用 TI SysConfig 重新生成这两个文件，并核对芯片、引脚和时钟配置。

**烧录前**请核对实物 MCU。设计报告中的 G3219 与本次编译的 G3519 目标有差异。确认硬件匹配后，先在不挂载钢球的情况下检查按键、OLED、IMU、灰度、UART 和电机方向。

源文件分工：

```text
firmware/empty.c                 任务状态机
firmware/keil/bsp/vision/        UART4 请求 / 帧解析
firmware/keil/bsp/jy61p/         钢球位置与摆杆角度控制
firmware/keil/bsp/gray/          8 路灰度与循迹偏差
firmware/keil/bsp/imu/           姿态、角度与角速度环
firmware/keil/bsp/bldc/          无刷执行机构接口
```

## 2. 部署视觉端

1. 将 `vision/steel_ball_vision_rtsp_uart4.py` 放到 MaixCAM2 可执行目录。
2. 将 `vision/models/*.mud` 与其引用的模型二进制部署到设备模型目录。仓库只提供 `.mud` 描述文件，不包含 `.axmodel`、`.onnx`、`.pt` 等大模型二进制。
3. 连接 UART4：视觉端 `TX=A21`、`RX=A22`，与 MCU 交叉连接并共地，波特率为 115200-8N1。
4. 在视觉端先确认：摄像头可出图、模型能加载、画面中钢球可检测、RTSP / UDP 输出正常。
5. 再接入 MCU，验证请求帧 `A3 B3 01 C3` 与 12 字节回包。

## 3. 协议联调

主控每次请求视觉数据时发送：

```text
A3 B3 01 C3
```

视觉端返回：

```text
A3 B3 | CURRENT_X_L CURRENT_X_H | UPDATE_X_L UPDATE_X_H | FLAG | 00 00 00 00 | C3
```

建议按下列顺序检查：

1. 断开电机，仅看串口日志，确认主控能稳定发起请求。
2. 只运行视觉端，确认 `CURRENT_X` 随钢球左右移动而变化。
3. 遮挡钢球，确认 `FLAG` 从 `1` 变为 `0`。
4. 接入控制链路，低幅度检查 `PID_ball_x()` 的正负号与摆杆实际运动方向。
5. 最后再启用车辆行走和灰度循迹，分别标定灰度方向、转向方向和偏航补偿。

## 4. PID 与任务标定顺序

建议把车辆运动与钢球平衡分离，按由内到外、由静到动的顺序进行：

1. 机械零点、摆杆限位和电机方向；
2. 姿态 / 角速度内环；
3. 钢球位置到摆杆目标角度的外环；
4. 视觉坐标零点与目标坐标；
5. 灰度循迹偏差及偏航补偿；
6. 任务状态机切换、直线和转弯联调；
7. 完整赛题流程。

## 5. 仓库级静态验证

在仓库根目录运行。发布包检查会拒绝 `firmware/keil/Objects/` 中的编译产物。若已用 µVision 直接构建，请在干净的检出目录中检查发布包。

```powershell
python tools/verify_open_source_package.py --source . --mode modified
```

检查项包括公开结构、MCU/视觉帧定义、视觉 Python 语法、资料与图片完整性、构建产物排除和常见凭据模式。它不能替代 Keil 实际编译、MaixCAM2 实机推理、串口示波/逻辑分析或实车性能测试。
