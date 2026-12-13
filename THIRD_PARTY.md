# 第三方组件与许可证

本仓库随源码分发完整的固件构建链，以下组件由第三方提供，各自保留原许可证：

| 组件 | 位置 | 许可证 | 来源 |
|---|---|---|---|
| STM32H7xx HAL Driver | `firmware/Vendor/STM32H7xx_HAL_Driver/` | BSD-3-Clause（STMicroelectronics） | STM32CubeH7，达妙 MC02 官方例程附带 |
| CMSIS Core / Device | `firmware/Vendor/CMSIS/` | Apache-2.0（ARM Limited） | ARM CMSIS 5 |
| FreeRTOS Kernel | `firmware/Vendor/FreeRTOS/` | MIT（Amazon / Richard Barry） | FreeRTOS V10 系列 |
| 启动文件 `startup_stm32h723xx.s` | `firmware/Vendor/startup/` | BSD-3-Clause（STMicroelectronics） | STM32CubeH7 |

上述许可证允许再分发与修改，保留版权声明即可。

## 未随仓库分发的内容

| 内容 | 原因 | 获取方式 |
|---|---|---|
| 达妙 MC02 使用说明书、原理图 PDF | 厂商版权，未确认可再分发 | 向厂商或原采购渠道索取 |
| TB6612 / LD-220MG / ULN2003A 数据手册 | 同上 | 厂商官网 |
| 4S 电池、分电盒、继电器等采购与实测记录 | 属项目内部资料 | 由负责人保管 |

硬件方案原文放在 `hardware/V3.2_hardware_plan.md`，用于工程自查；如公开仓库的可见范围
需要收紧，可由负责人决定是否保留该文件。

## 项目自身代码

`firmware/Firmware/`、`firmware/Tests/`、`firmware/Tools/`、`android/`、`pc_host/`、`docs/`
为本项目代码，版权归作者所有，未附带开源许可证。未经作者许可不得用于商业分发。
