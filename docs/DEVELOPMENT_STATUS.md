# 开发状态 V1.5.0ES

本文记录这一轮按 V1.5.0ES 任务书推进的阶段、证据与剩余项。
**当前状态以 [`CURRENT_STATE.md`](CURRENT_STATE.md) 为准。**

## 1. 阶段

| 阶段 | 内容 | 证据 |
|---|---|---|
| 0 | 基线核对：`rm_v_1_0` @ `bfddb31`；读 V3.2 全文与 Codex 审查意见 | `git log`、V3.2、`CODEX_REVIEW_V1.5.0.md` |
| 1 | 建立独立工程 `rm_v_1_5_0es`（源码/工具/安卓/上位机/Vendor 库） | 目录树、`firmware/Vendor` 自带 HAL/CMSIS/FreeRTOS |
| 2 | ES 硬件配置：独立逻辑供电、XT30 不接、PC4 诊断、ADC 2 级、RELAY_FEEDBACK=0 | `board_config.h`、`features.h`、`board.c` |
| 3 | V3.2 勘误落实：删回读、STATUS 0xFFFF、图纸与文档同步 | `snapshot.c`、`GPIO_MAP.md`、图纸 |
| 4 | 精简功能锁与自检：ES 单一配置、急停强制、链路不阻塞 | `profile.h`、`safety.c`、`app.c` |
| 5 | 关键缺陷整改 P0/P1（见 §2） | 代码 + 单元测试 |
| 6 | 三端：PRODUCT 身份、App 订阅/代次修复、PC 产品显示 | `product.c`、`BleLink.java`、`gui.py` |
| 7 | 构建与测试：Keil 0/0、两配置、主机 17 组、PC 15 项、Java 5 向量 | `TEST_REPORT.md` |
| 8 | 图纸：接线图 + 配电图（ES 版） | `diag_photo/*_v1.5.0es.*` |
| 9 | 文档与 Git：现行文档一套、独立仓库、分阶段提交、标签 | 仓库提交历史 |

## 2. 本轮修掉的问题（对应审查）

| 审查项 | 处置 |
|---|---|
| P0-01 动力就绪只看时序 | 引入 `power_verified`（恒 false）与"命令/未验证"表述；bit6/7 恒 0 |
| P0-02 采样失效仍运动 | ES 无电压授权项；键值失效只影响按键 |
| P0-03 故障当周期沿用旧 armed | 输出前后各算一次许可；故障即硬清零并拉低 STBY |
| P0-04 STOP 共队列/跨会话 | STOP 独立闩锁；请求带 session 与时间戳，超龄丢弃 |
| P1-01 5 ms 内阻塞 | ADC 1 ms/级；IMU 2 ms 超时，失败即停试 |
| P1-02 IWDG 不闭合 | 启动返回结果，失败禁止输出；停泊持续喂狗 |
| P1-03 安卓 READY/旧回调 | 订阅失败 → ERROR；回调校验当前 GATT |
| P1-04 编码器不独立/竞争 | 每轮独立判据；自由运行差值，不清零 |
| P1-05 Flash 满后永久失败 | 启动阶段满扇区压缩，写回最后有效参数 |
| P1-06 参数不生效 | revision 变化即 `apply_params()` |
| P1-07 IMU 旧值有效 | `imu_ok` 与 `imu_valid` 分离，失败清值 |
| P1-08 BENCH 不查急停 | ES 单一配置，始终强制急停；SIM 不编译输出 |

## 3. 明确不做的事

| 项 | 理由 |
|---|---|
| 电压保护 | 台架测不到动力电池，写一个阈值就是伪造 |
| 继电器触点反馈 | PA4/PA6 物理不可接（V3.2 C01） |
| 摄像头飞线 / 外挂 ADC | 未经授权的硬件改造，不作为默认方案 |
| 姿态融合 | IMU 只提供原始计数，未验证的融合不如不做 |
| 速度环默认开启 | 未标定 |
| 复位后自动恢复运动 | 安全纪律禁止 |

## 4. 剩余工作

全部剩余项依赖实物，列在 [`TEST_REPORT.md`](TEST_REPORT.md) §5（H1–H12）与
[`HARDWARE_TODO.md`](HARDWARE_TODO.md)。软件侧无已知未完成项；若实物验证发现问题，
按 `DEBUG_GUIDE.md` §7 定位。

## 5. Git 记录（本工程）

见仓库 `git log`：基线复制 → ES 配置 → V3.2 勘误 → 缺陷整改 → 三端 → 测试 → 文档/图纸 →
版本发布。每个阶段独立提交，便于审查逐段回看。
