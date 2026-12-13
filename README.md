# chen_bot V1.5.0ES — 台架工程版

面向 2027 年机甲杯中期考核的**独立台架工程**。它不是 V1.5.0 整车工程的升级，而是以
V1.5.0 为软件基线、以 V3.2 硬件勘误为依据、针对「缺少 MC02 XT30 连接线、主控改由 ST-Link
逻辑供电」这一实际条件单独维护的一套工程。

- **对外版本：V1.5.0ES**（固件数字版本仍为 1.5.0，产品身份由协议命令 `0x0F` 单独给出）
- **当前状态入口：[`docs/CURRENT_STATE.md`](docs/CURRENT_STATE.md)**
- **硬件依据：[`hardware/V3.2_hardware_plan.md`](hardware/V3.2_hardware_plan.md)**
- **软件基线来源：`chn1608/rm_v_1_0` @ `bfddb31`（V1.5.0）**
- **本工程仓库：https://github.com/chn1608/rm_v_1_5_0es**（标签 `v1.5.0es`）

## 目录

| 路径 | 内容 |
|---|---|
| `firmware/` | 固件工程（Keil MDK-ARM、源码、Vendor 库、测试、工具） |
| `firmware/MDK-ARM/chen_bot_v1.5.0es.hex` | 正式烧录文件 |
| `firmware/MDK-ARM/chen_bot_v1.5.0es.bin` | 同一镜像的 BIN |
| `firmware/Vendor/` | HAL / CMSIS / FreeRTOS（BSD-3 / Apache-2.0 / MIT），随仓库分发 |
| `android/` | 安卓遥控（独立 applicationId `com.chenbot.remote.es`）与 `chen_bot_v1.5.0es.apk` |
| `pc_host/` | PC 上位机（Python + pyserial） |
| `docs/` | 现行工程文档 |
| `diag_photo/` | 接线图与配电图（`*_v1.5.0es`） |
| `hardware/` | V3.2 硬件方案原文（只读参考） |

## 快速开始

```powershell
# 固件（Keil）：打开 firmware\MDK-ARM\chen_bot_v1_5_0es.uvprojx，F7
D:\keil5\UV4\UV4.exe -r firmware\MDK-ARM\chen_bot_v1_5_0es.uvprojx -j0

# 三配置（SIM / ES）用 armcc 直接构建 + 主机单元测试
cd firmware
python Tools\build.py arm --profile all
python Tools\build.py host

# 安卓 APK（无 Gradle）
cd ..\android; powershell -ExecutionPolicy Bypass -File .\build.ps1

# PC 上位机与协议测试
cd ..\pc_host; python gui.py
python -m unittest test_protocol test_vectors -v
```

仓库自带厂商库，**克隆后无需另外准备 `hard1/`**。

## 六项考核对应

| # | 考核内容 | 本工程实现 |
|---|---|---|
| 1 | 遥控对频与协议解包 | 安卓 App + ATK-BLE02 + 统一帧协议（CRC/序列/残帧） |
| 2 | 单片机与电脑串口通信 | USART1 115200 + PC 图形/命令行工具 |
| 3 | 动力设备角度控制 | LD-220MG（PE9 / TIM1_CH1，500–2500 µs） |
| 4 | 底盘速度控制 | TB6612 双路 PWM + 编码器测速（可选闭环） |
| 5 | 远程动力控制 | App ARM/MOTION/SERVO/STOP，双向应答 |
| 6 | Git 管理 | 独立仓库、分阶段提交、标签与可复现构建 |

## 三条硬纪律

1. **AI 不烧录、不带载、不伪造测试结果**；烧录与实机验证由负责人执行。
2. 台架**不能测量动力电池电压**，软件因此不做欠压/过压保护，只用 15A 保险与堵转限时；
   这不是"保护通过"，`docs/CURRENT_STATE.md` 里如实登记。
3. ES 与整车工程**完全隔离**：不同目录、不同仓库、不同 applicationId、不同产品身份。
