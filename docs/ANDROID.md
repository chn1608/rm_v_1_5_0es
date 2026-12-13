# 安卓遥控 V1.5.0ES

源码：`android/src/com/chenbot/remote/`（`MainActivity`、`BleLink`、`Protocol`）
产物：`android/chen_bot_v1.5.0es.apk`
包名：**`com.chenbot.remote.es`**（与整车 App `com.chenbot.remote` 并存，互不覆盖）
versionName `1.5.0ES` / versionCode `1` / targetSdk 35 / minSdk 23

## 1. 界面

**顶部状态栏**（整条背景随状态变色）：

| 显示 | 颜色 | 含义 |
|---|---|---|
| ● 未连接 | 灰 | 空闲/已断开 |
| ● 扫描中… | 橙 | 扫描中 |
| ● 正在连接 `xx:xx…` | 橙 | GATT 建链中 |
| ● 已连接，发现服务… | 橙 | 服务发现中 |
| ● 已就绪（可收发） | 绿 | 写 + 通知都成功 |
| ● 错误：… | 红 | 权限/扫描/连接/**订阅失败** |

第二行：设备名/地址。第三行：`TX / RX / 错误` 计数。
第四行：**产品与固件身份**——连接后自动查询 `0x0B` 与 `0x0F`，显示
`产品 V150ES · 台架工程版 · hw V3.2 · ES`，以及固件版本与功能位图。

**控件门控**：未到"已就绪"时方向键、ARM/DISARM、舵机全部禁用。

**遥测**：状态、控制权、VIN 电压、舵机脉宽、左右输出、左右实测转速、
`K1/K2 回读 未装配`、运行时间、动力/急停、故障名。

## 2. 操作

| 操作 | 效果 |
|---|---|
| 扫描设备 | 列出全部 BLE 设备（不按名字过滤） |
| 点设备 | 直连；长按可选 AUTO / 手动重连 / 通道选择 |
| ↑↓←→ | 按住连续发 MOTION（300‰，100 ms），松手归零 |
| STOP | 立即停止并断开动力，之后必须现场再使能 |
| ARM | 需要车上已按再使能，否则提示 `NAK 7` |
| 舵机滑块 | 500–2500 µs，松手发送 |
| PING | 连通性检查 |

切到后台只发一次零速（200 ms 后固件自动停），不强制现场再使能。

## 3. 本轮修正

- **订阅失败不再报"已就绪"**：CCCD 写入失败、缺少 CCCD、没有通知特征 → `STATE_ERROR`，
  控件保持禁用。看不到回复就不能声称可控。
- **旧连接回调隔离**：所有 GATT 回调校验 `g == 当前 gatt`，旧连接的断开回调不会关掉新连接。
- 去掉重复的 CCCD 订阅（原来会在选择通道前订阅一次）。
- 新增产品身份查询与显示；`0xFFFF` 显示为"未装配"。

## 4. 构建

```powershell
cd android
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

`aapt2 link`（写入 applicationId/versionName/targetSdk）→ `javac -encoding UTF-8` →
`d8 --min-api 23` → 合并 `classes.dex` → `zipalign -p 4` → `apksigner sign/verify`。

## 5. 排障

| 现象 | 先查 |
|---|---|
| 扫描不到 | 系统蓝牙；Android 12+ 权限；模块是否处于 AT 配置模式 |
| 连上就断 | 系统里"忘记设备"后重试（BLE MAC 变化会让旧绑定失效） |
| 停在"发现服务…" | 模块不是官方 GATT，长按手动选通道 |
| 红字"通知订阅失败" | 该通道无通知能力或权限不足；换通道 |
| ARM 一直 `NAK 7` | 车上没按再使能，或超过 60 s |
