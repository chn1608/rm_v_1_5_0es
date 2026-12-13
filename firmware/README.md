# 固件工程 chen_bot_v1_5_0es

STM32H723VGT6 / 达妙 MC02 的 V1.5.0ES 台架固件。分层结构、Keil 工程、Vendor 库、测试与
工具都在这里；工程文档见 [`../docs`](../docs)。

## 入口

| 内容 | 路径 |
|---|---|
| Keil 工程 | `MDK-ARM/chen_bot_v1_5_0es.uvprojx`（ST-Link V2 / 1 MB @ 0x08000000） |
| 正式镜像 | `MDK-ARM/chen_bot_v1.5.0es.hex` / `.bin` |
| 版本 | `Firmware/Config/version.h`（1.5.0，字符串 "1.5.0ES"） |
| 产品身份 | `Firmware/Service/product.c`（`V150ES`，协议 0x0F） |
| 引脚 | `Firmware/Config/board_config.h` |
| 功能开关 | `Firmware/Config/features.h` |
| 任务/周期 | `Firmware/Config/profile.h` |
| 当前状态 | [`../docs/CURRENT_STATE.md`](../docs/CURRENT_STATE.md) |

## 构建

```powershell
D:\keil5\UV4\UV4.exe -r MDK-ARM\chen_bot_v1_5_0es.uvprojx -j0   # 或打开工程 F7
python Tools\build.py arm --profile all                          # SIM + ES，armcc
python Tools\build.py host                                       # 主机单元测试
```

Keil Define：`STM32H723xx, USE_HAL_DRIVER, HSE_VALUE=24000000UL, CHEN_PROFILE=2, CHEN_FW_VERSION_STR="1.5.0"`。

## 目录

```
Firmware/
  main.c            启动顺序：安全引脚 → 时钟 → 总线 → 设备表 → 应用
  APP/app.c         五任务、STOP 闩锁、请求/应答环、控制步、快照
  Control/          safety / chassis / servo_ctrl / speed_loop / pid
  Service/          protocol / snapshot / param_store / product / faults
  Debug/            debug_service
  Config/           version / features / profile / board_config / params
  Device/           devices.h + Real + Mock + keys
  BSP/              board / imu / uart_link / lcd / timebase / layout.sct
  HMI/              页面渲染与字体
Tests/              test_core.c（17 组）、test_sim_profile.c
Tools/              build / keil_project / 图纸 / 模板
Vendor/             HAL（BSD-3）、CMSIS（Apache-2.0）、FreeRTOS（MIT）、startup
MDK-ARM/            Keil 工程、uvoptx、正式 hex/bin
```

## 配置

| 配置 | 真实输出 | 急停 | 用途 |
|---|---|---|---|
| SIM | 禁止（编译期） | 不监控 | 主机验证 |
| ES | 允许（需 ARM） | **强制** | 台架交付 |

## 纪律

- 上电无动力：K1/K2 断开、STBY 低、PWM 0。
- 再使能（PE3）一次性授权；急停断开即锁存 ESTOP。
- 200/300 ms 命令窗口、500 ms/10 s 断链降级、堵转 2 s 限时。
- 看门狗 500 ms，失败即禁止输出。
- **AI 不烧录、不带载、不伪造结果。**
