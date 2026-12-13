# PC 上位机 V1.5.0ES

Python 3 + pyserial。图形界面与命令行，链路 USART1（PA9/PA10，115200 8N1）。

```powershell
pip install pyserial
python gui.py            # 图形界面
python gui.py --demo     # 无硬件
python monitor.py --list-ports
python monitor.py --serial COM7 --samples 20 --period-ms 50
python -m unittest test_protocol test_vectors -v
```

| 文件 | 说明 |
|---|---|
| `gui.py` | tkinter 界面：状态栏（产品身份+固件）、遥测、VIN 趋势、事件日志 |
| `monitor.py` | CLI：JSON 输出、CSV、录制/回放 |
| `protocol.py` | 帧编解码、48/36 字节状态、PRODUCT、IMU、ACK |
| `test_protocol.py` / `test_vectors.py` | 15 项用例 + 共享向量 |
| `vectors.txt` | 三端共享字节向量 |

PC 只能监测与受限调试：不能 ARM/运动/舵机；STOP 允许；参数写受类别限制。

文档：[`../docs/PC_HOST.md`](../docs/PC_HOST.md)
