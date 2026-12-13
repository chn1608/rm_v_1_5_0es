# 软件架构 V1.5.0ES

## 1. 分层

```
APP        app.c           五任务、请求/应答环、STOP 闩锁、控制步、快照
Control    safety.c        安全状态机（唯一权威，含参数化超时）
           chassis.c       斜坡/换向/堵转守卫
           servo_ctrl.c    角度→脉宽、三点标定、速率限制
           speed_loop.c    轮速闭环（默认关闭，无有效测速则开环）
           pid.c           整数 PID
Service    protocol.c      帧编解码、CRC、解析器
           snapshot.c      48 字节状态与 20 字节健康
           param_store.c   参数记录（版本 2）+ Flash 追加写 + 启动压缩
           product.c       16 字节产品身份
           faults.c        故障名
Debug      debug_service.c 只读应答 + 状态变更应用 + 权限矩阵
Config     version / features / profile / board_config / params
Device     devices.h + Real（BSP 适配）+ Mock（SIM）+ keys
BSP        board.c         时钟、PWM、ADC（2 级）、编码器、继电器时序、IWDG、备份寄存器
           imu.c           BMI088（SPI2）
           uart_link.c     两路 UART 中断环 + 发送队列
           lcd.c / timebase.c / layout.sct
HMI        hmi.c + 字体/文本目录
```

规则：`APP/Control/Service/Debug/Device` 不含 HAL 头；只有 `BSP` 碰寄存器。
`param_store.c` 的 Flash 部分用 `#if defined(STM32H723xx)` 隔离，主机测试只编解码。

## 2. 任务与所有权

| 任务 | 周期 | 优先级 | 栈（字） | 职责 |
|---|---:|---:|---:|---|
| control | 5 ms | 5 | 512 | 采集、安全步、请求应用、输出、快照、喂狗判定 |
| comm | 5 ms | 4 | 512 | 两路 UART 收帧、只读应答、应答发送 |
| telemetry | 50 ms | 2 | 384 | PC 周期状态帧 |
| hmi | 20 ms | 1 | 1024 | 按键事件、本地操作、局部刷新 |
| diag | 1000 ms | 1 | 384 | 栈高水位、启动计数归档 |

只有 control 任务写 `Safety`、执行器输出和 `Snapshot`。comm 与 hmi 只投递请求。

## 3. 请求模型（本轮重点整改）

```
帧到达 → comm
   ├ STOP/DISARM → 置 stop_latch（不进队列）→ ACK
   ├ 只读命令 → debug_inline → 应答环
   └ 其它 → Request{type,seq,payload,epoch=当前 session,t_ms} → 请求环
control 每周期：
   1) stop_latch → safety_stop（最高优先）
   2) safety_step
   3) 逐条取请求：
        MOTION/SERVO 若 epoch≠当前 session 或 now-t_ms>200ms → NAK(STATE)，不执行
        PARAM_SAVE 仅在未 ARM 时先断输出再写 Flash
        debug_apply → 应答环
   4) params.revision 变化 → apply_params()
   5) 计算 armed → 输出 → 后置检查（堵转/编码器）→ 若故障则当周期硬清零
```

## 4. 安全状态机

```
BOOT → SELF_TEST → STANDBY ⇄ {LOCAL_ACTIVE, REMOTE_ACTIVE}
                      └→ FAULT / ESTOP（锁存，只能由 PE3 清除）
```

- 硬故障：急停、互锁、断链 10 s、设备失败、看门狗、参数/存储错误 → 断电 + 需再使能。
- 软故障：MOTION 超时、堵转、编码器无反馈、控制循环超时 → 清运动权限、保动力、重新 ARM 即清。
- `want_power` = 已 ARM 或仍在监督的远程会话；显式停止/硬故障立即关闭。

## 5. 电源与执行时序

```
ARM → K2 吸合 → 100 ms → K1 吸合 → power_ready（命令完成，不是触点在位）
舵机在动力就绪前保持 1500 µs；STBY 仅在 已ARM ∧ power_ready 时拉高
断电：K1 断 → 100 ms → K2 断
```

## 6. 数据有效性

`Reading{value,time,source,valid}` 贯穿全工程：
- 电池电压：`absent`（无通道）
- K1/K2 回读：状态帧 0xFFFF（未装配）
- 电流/舵机位置：`absent`
- 编码器：`measured`（就绪时）
- IMU：`imu_ok`（存在）与 `imu_valid`（本次样本）分开

## 7. 关键决策

| 决策 | 理由 |
|---|---|
| 保持 48 字节状态布局 | 三端解码器与向量不变，只把两个不存在的字段标为未装配 |
| 用 PRODUCT 命令区分 ES | 数字版本无法区分镜像，独立命令最直观且不占用功能位 |
| STOP 走闩锁而非队列 | 队列满/控制权不符都不能阻止停止 |
| 参数记录版本 2 | 参数表不同，跨镜像必须拒绝 |
| 不引入 DMA | 115200 × 2 路，中断足够，且避开 H7 D-Cache 一致性问题 |
| 速度环默认关 | 轮径与最高转速未实测 |
