# 构建、烧录与调试 V1.5.0ES

> **AI 不烧录、不带载、不行实测。** 本文只给可复现步骤；所有实物操作由负责人执行。

## 1. 构建环境

- Keil MDK-ARM，Arm Compiler 5（V5.06 update 5）
- GCC（主机单元测试，MinGW 8.1 或更高）
- Python 3.10+（构建脚本、上位机）；pyserial（上位机运行）
- JDK 17 + Android SDK build-tools 34.0.0 / platforms/android-35（APK）

仓库自带 `firmware/Vendor`（HAL / CMSIS / FreeRTOS），克隆后无需外部依赖。

## 2. 构建

```powershell
# Keil 图形界面：打开 firmware\MDK-ARM\chen_bot_v1_5_0es.uvprojx，F7
# 命令行全量重建：
D:\keil5\UV4\UV4.exe -r firmware\MDK-ARM\chen_bot_v1_5_0es.uvprojx -j0 -o build.log

# armcc 直接构建两个配置（SIM/ES），不依赖 Keil 工程：
cd firmware
python Tools\build.py arm --profile all

# 主机单元测试 + SIM 契约：
python Tools\build.py host
```

产物：`build\keil\chen_bot_v1_5_0es\chen_bot_v1_5_0es.hex`，复制为
`firmware\MDK-ARM\chen_bot_v1.5.0es.hex`；BIN 用 `fromelf --bin` 生成。

工程 Define：`STM32H723xx, USE_HAL_DRIVER, HSE_VALUE=24000000UL, CHEN_PROFILE=2, CHEN_FW_VERSION_STR="1.5.0"`。
产品身份由 `Service/product.c` 给出，不依赖 Define。

## 3. 重新生成工程与图纸

```powershell
cd firmware
python Tools\keil_project.py        # 从 Tools/template 生成 uvprojx
python Tools\set_stlink_debugger.py # 强制 ST-Link V2
python Tools\wiring_diagram.py      # diag_photo/wiring_v1.5.0es.*
python Tools\power_diagram.py       # diag_photo/power_distribution_v1.5.0es.*
```

## 4. 烧录（负责人执行）

1. ST-Link V2 接 SWD：`P1.2=GND`、`P1.3=SWCLK`、`P1.4=SWDIO`；**P1.1 仅参考，不输入 5 V**。
2. 逻辑供电走已确认的 ST-Link 供电入口；**不得**向 VIN/XT30 输入 5 V。
3. Keil → Download（F8）烧 `chen_bot_v1.5.0es.hex`。
4. 复位后 LCD 顶栏应显示 **V1.5.0ES**；用 PC 工具读 `0x0F` 应返回 `V150ES`。

**首上电**：串 ShortSaver（1 A 档）确认无短路 → 移除 → 分级加载（先逻辑、再电机、再舵机）。

## 5. 参数表（21 项，`Config/params.c`）

| id | 名称 | 范围 | 默认 | 类别 | 单位 |
|---:|---|---|---:|---|---|
| 0 | telemetry_ms | 20–1000 | 50 | 运行 | ms |
| 1 | motor_limit | 100–1000 | 1000 | 安全 | ‰ |
| 2 | motor_ramp | 1–200 | 40 | 运行 | ‰/tick |
| 3 | reversal_ticks | 0–200 | 20 | 安全 | tick |
| 4 | servo_center_us | 1000–2000 | 1500 | 标定 | µs |
| 5 | servo_min_us | 500–1500 | 500 | 标定 | µs |
| 6 | servo_max_us | 1500–2500 | 2500 | 标定 | µs |
| 7 | servo_slew_us | 1–50 | 8 | 运行 | µs/tick |
| 8 | motion_timeout_ms | 50–1000 | 200 | 安全 | ms |
| 9 | servo_timeout_ms | 50–1000 | 300 | 安全 | ms |
| 10 | link_timeout_ms | 200–5000 | 500 | 安全 | ms |
| 11 | arm_require_local | 0–1 | 1 | 安全 | — |
| 12 | vin_gain_milli | 5000–15000 | 8864 | 标定 | mV/count×1000 |
| 13 | vin_offset_mv | −2000–2000 | 0 | 标定 | mV |
| 14 | speed_loop | 0–1 | 0 | 安全 | — |
| 15 | motor_max_rpm | 20–1000 | 150 | 标定 | rpm |
| 16 | pid_kp | 0–20000 | 1200 | 标定 | ×1000 |
| 17 | pid_ki | 0–20000 | 400 | 标定 | ×1000 |
| 18 | pid_kd | 0–20000 | 0 | 标定 | ×1000 |
| 19 | stall_pwm | 200–1000 | 700 | 安全 | ‰ |
| 20 | stall_ms | 200–5000 | 2000 | 安全 | ms |

**参数变更立即生效**：`apply_params()` 在 revision 变化时重配底盘斜坡/限幅、舵机标定与速率、
速度环增益、ADC 系数与两类超时。保存后重启再从 Flash 载入。

ES 删除了 V1.5.0 的 `vbat_min_mv` / `vbat_max_mv` / `k1_*` / `k2_*`：没有对应硬件，留着就是骗人。
记录版本号升到 **2**，旧镜像的参数记录不会被 ES 载入。

## 6. 标定

### 6.1 舵机中位与限位（必做）

1. 只给舵机上电（K2 闭合、K1 断开），`SERVO 1500` 找机械中位。
2. 逐 20 µs 逼近 `servo_min_us` / `servo_max_us`，不顶限位为止。
3. 写入并 `PARAM_SAVE`；中心必须在两者之间（`PARAM_SET` 校验）。

### 6.2 编码器方向与比例

1. 手转左轮正方向，确认 `rpm_left` 符号与机械前进一致；不一致则交换 A/B 或在参数里取负（当前无该参数，需改线或改代码）。
2. 空载开环 200/400/600/800/1000‰，记录稳定 rpm → 填 `motor_max_rpm`。

### 6.3 速度环（可选）

默认关闭（`speed_loop=0`）。开启前先完成 6.2，然后从小 `pid_kp`（如 300）逐步加。

### 6.4 PC4 诊断标定（可选）

PC4 在 ES 只反映板载 VIN 轨，不参与任何保护。如需读数准确，用两点法写
`vin_gain_milli` / `vin_offset_mv`；**不要**把它当成电池电压。

## 7. 故障判读

| 现象 | 原因 | 处理 |
|---|---|---|
| LCD 顶栏不是 V1.5.0ES | 烧的是别的镜像 | 重烧 `chen_bot_v1.5.0es.hex` |
| `急停 触发`，ARM 被拒 | PE2 未闭合（急停链断开或未接线） | 检查 NC2 接线；闭合后按 PE3 |
| ARM 返回 `NAK 7` | 未按再使能或超过 60 s | 按车上绿色按钮后立即 ARM |
| 故障 0x0004 | 断链 10 s，已断电 | 重连后按 PE3 再 ARM |
| 故障 0x0008 | 200 ms 无新 MOTION | 重新 ARM（软故障） |
| 故障 0x0800 | 满占空比 2 s（堵转） | 查卡阻，降低指令 |
| 故障 0x0200 | 上次是看门狗复位 | 看健康位图与栈高水位 |
| 状态帧 40/42 = 65535 | **正常**：ES 无继电器回读通道 | 不是故障 |
| 电池电压恒 0 | **正常**：ES 测不到动力电池 | 不是故障 |

## 8. 调试纪律

- 只用 `STATUS/HEALTH/VERSION/FAULTS/PRODUCT/IMU` 观测，不加探针固件。
- 任何提高输出、改互锁、改超时的操作走参数表并留记录。
- 实物结论写进 `TEST_REPORT.md`，不写进代码注释冒充事实。
