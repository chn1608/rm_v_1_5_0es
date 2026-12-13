# 外设与资源占用 V1.5.0ES

时钟：HSE 24 MHz → PLL1 480 MHz SYSCLK，AHB 240 MHz，APB1/2/3/4 = 120 MHz（定时器 240 MHz）。
HAL 时基为 TIM6（1 ms）。

## 定时器

| 定时器 | 用途 | 关键配置 | 备注 |
|---|---|---|---|
| TIM1 | 舵机 PWM（PE9/CH1） | PSC 239 → 1 MHz，ARR 19999 → 50 Hz | 时基在 TIM6 |
| TIM2 | **保留** | 不初始化 | 未来 CAN 节拍，不复用 |
| TIM3 | 左编码器 | 编码器模式 TI12，ARR 0xFFFF，滤波 4 | PB4/PB5，AF2 |
| TIM4 | 右编码器 | 同上 | PB6/PB7，AF2 |
| TIM5 | 电机 PWM A/B | PSC 11 → 20 MHz，ARR 999 → 20 kHz | PA0 CH1 / PA2 CH3 |
| TIM6 | HAL 时基 | 1 MHz，ARR 999 | 1 ms tick |

## 串口

| 外设 | 引脚 | 波特率 | 中断优先级 | 缓冲 |
|---|---|---|---|---|
| USART1 | PA9/PA10 | 115200 | 7 | RX 环 256 B / TX 队 192 B（64 B 分块） |
| UART7 | PE8/PE7 | 115200 | 7 | 同上 |

逐字节中断接收（不用 DMA，避免 D-Cache 一致性进入安全路径）；发送为中断驱动队列，
调用方永不阻塞；任一链路出错后无条件重挂接收。

## ADC

| 项 | 值 |
|---|---|
| 实例 | ADC1，12 bit，异步时钟 PLL2/8 |
| 序列 | **2 级**：INP4(PC4) → INP19(PA5) |
| 触发 | 软件触发，每 5 ms 由 control 任务全扫一次 |
| 采样时间 | 32.5 周期 |
| 轮询超时 | 每级 1 ms（有界） |

PA4/PA6 不配置：V3.2 取消了继电器回读，这两个脚只在摄像头座上。

## SPI

| 外设 | 引脚 | 用途 | 参数 |
|---|---|---|---|
| SPI1 | PB3(SCK) PD7(MOSI) PE15(CS) PD10(DC) | ST7789V2 LCD | 主机，8 bit |
| SPI2 | PB13(SCK) PC1(MOSI) PC2_C(MISO)，CS PC0/PC3 | BMI088 | 主机，模式 3，7.5 MHz |

## 存储

| 区域 | 地址 | 用途 |
|---|---|---|
| Flash 扇区 0–6 | `0x0800_0000`–`0x080D_FFFF` | 代码与常量（scatter 限制 896 KB） |
| Flash 扇区 7 | `0x080E_0000`–`0x080F_FFFF` | 参数记录（追加写，启动时整理） |
| DTCM | `0x2000_0000` + 128 KB | RW + ZI + 静态任务栈 |
| RTC 备份寄存器 | BKP0…BKP7 | 启动计数、复位原因、异常原因、参数幻数 |

## 中断与优先级

| 中断 | 抢占优先级 | 说明 |
|---|---:|---|
| TIM6_DAC | HAL 默认 | 1 ms 时基 |
| USART1 / UART7 | 7 | 高于 `configMAX_SYSCALL_INTERRUPT_PRIORITY`(5) 的数值=更低，可安全调用 FromISR |
| SysTick / PendSV | 15 | FreeRTOS 内核 |

规则：ISR 只做搬运与重新挂接收；不解析协议、不阻塞、不打日志。

## Flash 使用（Keil 全量重建）

| 项 | 值 |
|---|---|
| Code | 63,324 B |
| RO-data | 10,968 B |
| RW-data | 204 B |
| ZI-data | 25,292 B |
| BIN | 74,496 B |
| 占用率（896 KB 可用） | ≈ 8.3 % |

## 栈与堆

`configSUPPORT_STATIC_ALLOCATION=1`、`configSUPPORT_DYNAMIC_ALLOCATION=0`：无堆，所有任务栈与
TCB 都是静态数组；`diag` 任务每秒记录最小剩余栈字数写入状态帧。

## 看门狗

| 项 | 值 |
|---|---|
| 实例 | IWDG1，LSI ≈32 kHz，/32 → 1 kHz |
| 超时 | 500 ms |
| 喂狗 | control 任务，仅五任务心跳全部在窗口内 |
| 健康窗口 | control 30 / comm 60 / hmi 150 / telemetry 300 / diag 2500 ms |
| 启动失败 | `board_iwdg_start()` 返回 false → 锁存 `FAULT_WATCHDOG`，禁止真实输出 |
| 停泊态 | `board_fatal()` 持续喂狗，避免复位风暴 |
