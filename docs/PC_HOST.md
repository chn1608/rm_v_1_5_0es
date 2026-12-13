# PC 上位机 V1.5.0ES

位置：`pc_host/`（Python 3 + pyserial）
链路：PC ↔ USB-UART 桥（3.3 V TTL，VCC 不接）↔ USART1（PA9/PA10，115200 8N1）

## 1. 图形界面

```powershell
cd pc_host
python gui.py            # 真实串口
python gui.py --demo     # 本地造数，无需硬件
```

| 区域 | 内容 |
|---|---|
| 顶部 | 串口、波特率、连接、链路状态、**产品身份 + 固件版本 + 功能位图** |
| 大字区 | VIN 电压、系统状态、控制权 |
| 指标区 | 运行时间、舵机脉冲/角度、左右输出、左右转速、K1/K2（显示"未装配"）、满占空计时、最坏循环、帧计数、电流 |
| 左下 | VIN 趋势（最近 120 点） |
| 右下 | 事件日志 |
| 页脚 | `链路：USART1 PA9/PA10 · 115200 8N1 · 协议 0x10 · 上位机 V1.5.0ES` |

- 通信在后台线程，UI 从队列取数据。
- 单实例运行。
- 断开后读数显示 `--`，不会把旧值伪装成实时值。
- 连接后自动请求 `0x0B` 与 `0x0F`，产品身份与数字版本同时显示。

## 2. 命令行

```powershell
python monitor.py --list-ports
python monitor.py --serial COM7 --samples 20 --period-ms 50
python monitor.py --serial COM7 --record run.bin
python monitor.py --replay run.bin --csv run.csv
```

每行输出一个 JSON（含 `state/owner/vin_mv/faults/fault_names/rpm_left/k1_mv...`），
`k1_mv/k2_mv` 在 ES 上为 `null`。

## 3. 权限

PC 只监测 + 受限调试：STATUS/HEALTH/VERSION/FAULTS/PRODUCT/PARAM_GET 可读；
运行时参数可写；停机时可保存参数；**不能** ARM/MOTION/SERVO；STOP 允许。

## 4. 测试

```powershell
python -m unittest test_protocol test_vectors -v
```

15 项：帧向量、CRC 参考值、解码环回、损坏 CRC、48 字节单位、36 字节兼容、故障名、
版本应答、NAK 原因码、共享 vectors.txt、**PRODUCT 记录**、**0xFFFF 未装配**。

## 5. 常见问题

| 现象 | 处理 |
|---|---|
| 找不到串口 | 装 CH340/CP210x 驱动；`--list-ports` 确认 |
| 一直"没有收到状态帧" | TX/RX 是否交叉、是否共地、波特率 |
| 产品显示 `?` | 固件过旧或不是 ES 镜像 |
| VIN 显示 0 | 正常：PC4 是板载 VIN 轨，诊断用 |
