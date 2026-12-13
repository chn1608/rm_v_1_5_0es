# 测试报告 V1.5.0ES

日期：2026-12-13　｜　版本：V1.5.0ES　｜　环境：本机 Windows，Keil V5.06 update 5，GCC 8.1.0，
Python 3.14，JDK 17，Android build-tools 34.0.0 / android-35

**规则**：只记录实际执行过的结果。需要实物才能判定的项目列在 §5，未打勾。

## 1. 构建

| 项目 | 命令 | 结果 |
|---|---|---|
| Keil 全量重建 | `UV4.exe -r firmware\MDK-ARM\chen_bot_v1_5_0es.uvprojx -j0` | **0 Error / 0 Warning** |
| 镜像尺寸 | — | Code 63,324 / RO-data 10,968 / RW-data 204 / ZI-data 25,292 |
| ARM SIM | `python Tools\build.py arm --profile SIM` | 通过，无警告 |
| ARM ES | `python Tools\build.py arm --profile ES` | 通过，无警告 |
| HEX | Keil + fromelf | 209,588 B |
| BIN | `fromelf --bin` | 74,496 B |
| 安卓 APK | `powershell -File android\build.ps1` | 通过；`aapt2`：`com.chenbot.remote.es`，versionCode 1，versionName 1.5.0ES，targetSdk 35 |
| **干净克隆复现** | `git clone https://github.com/chn1608/rm_v_1_5_0es` 后重跑以上全部 | Keil 0/0（Code 63324 / RO 10968 / RW 204 / ZI 25292）、主机测试、PC 15 项、Java 5 向量全部通过；hex/apk 哈希与交付物一致 |

## 2. 主机单元测试（GCC，`python Tools\build.py host`）

17 组用例 + SIM 契约，全部通过：

| 组 | 覆盖内容 |
|---|---|
| protocol | 编码/CRC、逐字节重组、前导噪声、损坏 CRC、粘包、粘帧过期、重同步 |
| params | 21 项默认值、越界拒绝、类别停机约束、舵机耦合、命名查找、CRC 检测 |
| param_store | 记录编解码、单比特翻转拒绝、越界拒绝、**版本 1 记录被拒**、无 Flash 时如实失败 |
| product | `V150ES` 记录、类型/硬件版本/编译配置字段 |
| safety_arm | 再使能前置、PC 不可 ARM、会话递增、序列号严格递增、越界拒绝 |
| safety_timeouts | 参数化窗口立即生效、非法值被忽略 |
| safety_servo | 300 ms 舵机超时不拖累底盘、保持最后脉宽 |
| safety_link | 500 ms 降级保动力、10 s 断电锁存、恢复需再使能 |
| safety_stop | STOP 立即清权限、断电请求、需要重新再使能 |
| safety_estop | 急停锁存、旋出不自动恢复 |
| chassis | 斜坡、差速、换向过零、无权限归零 |
| stall_guard | 满占空 500 ms 触发、释放、低占空不误触 |
| servo | 中位、速率限制、三点映射、非法标定拒绝 |
| pid | 比例、饱和与抗积分饱和、非法配置拒绝 |
| speed_loop | 关闭直通、无测量退化、单位增益、零命令复位 |
| keys | 官方窗口、间隙不误触、消抖与回弹 |
| snapshot | 48 字节布局、**40/42 = 0xFFFF 未装配**、bit6/7 恒 0、电池源 absent、看门狗故障位 |
| debug | 只读/状态变更分流、PRODUCT 16 字节、VERSION 12 字节与功能位、IMU 存在/样本分离、参数权限、`NAK 7`、运动中拒存 |

SIM 契约（独立可执行文件，`-DCHEN_PROFILE=1`）：`CHEN_REAL_OUTPUTS==0`；再使能后仍无法 ARM；
MOTION/SERVO 被拒；`want_power` 恒 false。

## 3. PC 与安卓

| 项目 | 命令 | 结果 |
|---|---|---|
| PC 协议用例 | `python -m unittest test_protocol test_vectors` | **15 项通过**（含 PRODUCT 与 0xFFFF 未装配） |
| 安卓协议向量 | `javac` + `java com.chenbot.remote.ProtocolVectorTest pc_host\vectors.txt` | `android protocol vectors ok (5 vectors)` |

三端使用同一份 `pc_host/vectors.txt`：C（test_core）、Python（test_vectors）、Java（ProtocolVectorTest）。

## 4. 产物哈希

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `firmware/MDK-ARM/chen_bot_v1.5.0es.hex` | 209,588 B | `77D731ECE1F94EF53C9E30906A4DF23FCCA9513430AB781030F4CCB1A7CD8240` |
| `firmware/MDK-ARM/chen_bot_v1.5.0es.bin` | 74,496 B | `6DB3B6B622FBCDE00F3850870575E5925ECC367209D54CCC0EFF1AE81E888B0E` |
| `android/chen_bot_v1.5.0es.apk` | 29,075 B | `F334BC0690A0490594F1ECF88BF9E36E4FDEA6CCD3D70E6782FDA66F5E0BB3DF` |


## 5. 实物验证（未执行，需负责人完成）

| # | 项目 | 判据 | 状态 |
|---|---|---|---|
| H1 | 烧录后身份 | LCD `V1.5.0ES`；`0x0B` = 1/5/0；`0x0F` = `V150ES` | 未执行 |
| H2 | 逻辑供电 | ST-Link 供电稳定、共地、无反向灌电 | 未执行 |
| H3 | 串口 | PC 收到状态帧，无 CRC 错误 | 未复测（V1.4.2 曾实测） |
| H4 | 蓝牙 | App 连接、双向应答、TX/RX 计数增长 | 未执行 |
| H5 | 急停 | 按下失电、主控仍工作、状态帧显示触发 | 未执行 |
| H6 | 再使能 | 未按时 `NAK 7`，按下后 ARM 成功 | 未执行 |
| H7 | 电机 | 正反转、多档、双路独立/联合 | 未执行 |
| H8 | 编码器 | 计数与方向、有效 RPM | 未执行 |
| H9 | 舵机 | 中位、多档、限位标定 | 未执行 |
| H10 | 断链 | 500 ms 停运动保继电器、10 s 断电锁存 | 未执行 |
| H11 | 30 min | 无复位、无热关断 | 未执行 |
| H12 | 堵转 | 满占空 2 s 归零并报 stall | 未执行 |

## 6. 复现

```powershell
cd firmware
python Tools\build.py host
python Tools\build.py arm --profile all
D:\keil5\UV4\UV4.exe -r MDK-ARM\chen_bot_v1_5_0es.uvprojx -j0
# 复制 hex → MDK-ARM\chen_bot_v1.5.0es.hex；fromelf --bin 生成 BIN
cd ..\android; powershell -ExecutionPolicy Bypass -File .\build.ps1
cd ..\pc_host; python -m unittest test_protocol test_vectors -v
```

## 7. 局限

- 编码器 4680 计数/圈只用器件参数换算，**未在实车核对**；方向未实测。
- 速度闭环默认关闭，PID 与 `motor_max_rpm` 是未标定的占位值。
- Flash 参数记录只在主机侧验证编解码，**未做掉电中断测试**；满扇区压缩需实物验证。
- 看门狗只在代码层面成立，实际复位行为未验证。
- 安卓只做了构建与静态校验，未在真机完成一次完整遥控。
- 台架无法测量动力电池，**电压保护不存在**，不得把"没有报欠压"当成电池正常。
