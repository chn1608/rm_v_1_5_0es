# FreeRTOS 任务与实时性 V1.5.0ES

## 1. 任务表（与 `Firmware/APP/app.c`、`Config/profile.h` 一致）

| 任务 | 周期 | 优先级 | 栈（字/字节） | 健康窗口 | 职责 |
|---|---:|---:|---:|---:|---|
| control | 5 ms | 5 | 512 / 2048 | 30 ms | ADC、按键消抖、安全步、请求应用、输出、快照、喂狗 |
| comm | 5 ms | 4 | 512 / 2048 | 60 ms | 两路 UART 收帧、只读应答、应答发送 |
| telemetry | 50 ms | 2 | 384 / 1536 | 300 ms | PC 状态帧 |
| hmi | 20 ms | 1 | 1024 / 4096 | 150 ms | 按键、本地操作、逐带刷新 |
| diag | 1000 ms | 1 | 384 / 1536 | 2500 ms | 栈高水位、启动计数 |
| idle | 静态 | 0 | 128 / 512 | — | 空闲 |

抢占式，`configTICK_RATE_HZ=1000`，`configMAX_PRIORITIES=8`；周期任务用 `vTaskDelayUntil`。

## 2. 数据通道

| 通道 | 方向 | 实现 | 容量 |
|---|---|---|---|
| STOP 闩锁 | comm/hmi → control | `volatile bool` | 1 |
| 请求环 | comm/hmi → control | `Request[16]`，SPSC + 临界区 | 16 |
| 应答环 | control → comm | `ReplySlot[16]` | 16 |
| 按键事件 | control → hmi | `uint8_t[4]` | 4 |
| 状态快照 | control → 读者 | 整体拷贝 + 临界区 | 1 |
| UART RX/TX | ISR ↔ 任务 | 环 256 B / 队 192 B | 每链路 |

无动态内存（`configSUPPORT_DYNAMIC_ALLOCATION=0`），不存在泄漏；队列满丢弃并计数。

## 3. 实时性

- `DWT->CYCCNT` 记录每次控制步的真实耗时，最大值写状态帧偏移 32 与健康帧。
- 超过 20 ms 置软故障 `overrun` 并停止喂狗。
- 关键路径的有界等待：ADC 每级 1 ms；IMU 单次传输 2 ms，失败即标记无效并停止重试；
  Flash 写入约 1 ms（追加写，不擦扇区）。
- 记录值来自实机才有意义；当前无实物长跑数据，见 `TEST_REPORT.md`。

## 4. 看门狗

```c
mask = 0;
if (now - beat[control]   < 30)   mask |= CONTROL;
if (now - beat[comm]      < 60)   mask |= COMM;
if (now - beat[hmi]       < 150)  mask |= HMI;
if (now - beat[telemetry] < 300)  mask |= TELEMETRY;
if (now - beat[diag]      < 2500) mask |= DIAG;
if (mask == HEALTH_ALL) board_iwdg_feed();
```

- 启动失败 → `FAULT_WATCHDOG` 锁存，真实输出被禁止。
- 复位原因写 RTC 备份寄存器，启动时转成故障位；不会自动恢复运动。
- 停泊态（`board_fatal`）持续喂狗，避免"复位风暴"掩盖真实故障。

## 5. 中断约束

- ISR 只搬字节、重挂接收、唤醒发送；不解析协议、不阻塞。
- 不使用 DMA，避免 D-Cache 一致性问题进入安全路径。
- 所有外设等待有超时：ADC 1 ms/级、VOS 就绪 100 ms、LSI 与 IWDG 寄存器更新有循环上限。

## 6. 栈余量

`diag` 每秒取 5 个任务的最小剩余字数写入状态帧（`stack_min_free`）。实物长跑应保留 ≥25% 余量。
