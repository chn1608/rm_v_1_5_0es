# GPIO 与引脚分配 V1.5.0ES

来源：`firmware/Firmware/Config/board_config.h`（唯一常量来源）+ V3.2 §5 + 板上实测。
级别：**L0** 板载固定｜**L1** 人工接线并确认｜**L2** 规划/不可用。

## 电机驱动（TB6612FNG）

| 信号 | MCU | 复用 | 方向 | 级别 |
|---|---|---|---|---|
| PWMA | PA0 | TIM5_CH1（20 kHz） | 出 | L1 |
| PWMB | PA2 | TIM5_CH3（20 kHz） | 出 | L1 |
| AIN1 / AIN2 | PE13 / PE14 | GPIO | 出 | L1 |
| BIN1 / BIN2 | PC12 / PC11 | GPIO | 出 | L1 |
| STBY | PC10 | GPIO（高=使能） | 出 | L1 |

## 编码器

| 信号 | MCU | 定时器 | 级别 | 备注 |
|---|---|---|---|---|
| E1A / E1B（左） | PB4 / PB5 | TIM3_CH1/CH2 | L1 | FT 引脚；建议串 100–330 Ω |
| E2A / E2B（右） | PB6 / PB7 | TIM4_CH1/CH2 | L1 | 同上；PB4 默认 NJTRST，本工程只用 SWD |

计数：13 线 × 90 减速 × 4 = 4680/输出圈（方向待实测）。

## 安全链

| 信号 | MCU | 方向 | 级别 | 说明 |
|---|---|---|---|---|
| K1 驱动 | PE1 | 出 | L1 | → ULN IN1 → K1 线圈−（5 V → TB6612 VM） |
| K2 驱动 | PE0 | 出 | L1 | → ULN IN2 → K2 线圈−（16.8 V → UBEC） |
| 急停健康 | PE2 | 入 | L1 | 2NC 干接点，内部上拉，**闭合=健康** |
| 再使能 | PE3 | 入 | L1 | NO 按钮，内部上拉，按下=闭合，40 ms 消抖 |

## 模拟采样（ADC1，2 级）

| 级 | 通道 | 引脚 | 分压 | 满量程 | 用途 |
|---:|---|---|---|---:|---|
| 1 | INP4 | PC4 | 板载 100k/10k = 11× | 36.3 V | 板载 VIN（**诊断，非电池**） |
| 2 | INP19 | PA5 | 模块电阻梯 | 3.3 V | 五向键 |

PA4（INP18）与 PA6（INP3）**不配置、不接线**：二者只引到 24Pin 摄像头座（V3.2 §0.2）。

## 通信

| 接口 | 引脚 | 参数 | 级别 |
|---|---|---|---|
| USART1 TX / RX | PA9 / PA10 | 115200 8N1，3.3 V TTL | L1 |
| UART7 TX / RX | PE8 / PE7 | 115200 8N1，BLE | L2 |
| BLE LINK | PD14 | 入，低=已连接 | L2 |
| BLE STA | PD15 | 入，极性未确认，仅诊断 | L2 |
| SWDIO / SWCLK | PA13 / PA14 | ST-Link V2 | L0 |

## LCD（SPI1）

| 信号 | 引脚 | 信号 | 引脚 |
|---|---|---|---|
| SCK | PB3 | DC | PD10 |
| MOSI | PD7 | BLK | PB10 |
| CS | PE15 | RST | PB11 |
| KEY | PA5 | — | — |

## 舵机

| 信号 | 引脚 | 参数 |
|---|---|---|
| PWM | PE9 | TIM1_CH1，50 Hz，500–2500 µs，中位 1500 µs |

## IMU（BMI088，SPI2）

| 信号 | MCU | 说明 |
|---|---|---|
| SPI2_SCK | PB13 | AF5 |
| SPI2_MOSI | PC1 | AF5 |
| SPI2_MISO | PC2_C | AF5；需清 `SYSCFG_PMCR_PC2SO` |
| ACCEL_CS / GYRO_CS | PC0 / PC3 | 输出，空闲高 |

## 禁止占用 / 保留

| 引脚/资源 | 原因 |
|---|---|
| PA1 / PB0 / PA3 | 板载 W25Q64（OCTOSPI） |
| PB15 / PA15 | 板载蜂鸣器 / 用户按键，本工程不驱动 |
| TIM2 | 保留给未来 CAN 电机 1 ms 节拍，不复用 |
| PA4 / PA6 | 摄像头座（DCMI_HSYNC / DCMI_PIXCLK），不接 |
| PD0 / PD1 | CAN 已移除，普通 GPIO 预留 |

## 与 V1.5.0 整车工程的差异

| 项 | V1.5.0 | V1.5.0ES |
|---|---|---|
| ADC 级数 | 4（含 PA4/PA6） | **2**（PC4、PA5） |
| K1/K2 回读 | 由 PA4/PA6 推断 | **删除**，功能位 bit3=0 |
| PC4 含义 | 母线（电池） | 板载 VIN（逻辑供电） |
| 急停输入 | RUN 强制、BENCH 不查 | **ES 始终强制** |
