# 安卓遥控 chen_bot_v1_5_0es

BLE 透传遥控端。包名 **`com.chenbot.remote.es`**，versionName `1.5.0ES`，versionCode 1。

## 功能

- 顶部六态状态栏（未连接/扫描/连接中/发现服务/已就绪/错误）+ 对端地址 + TX/RX/错误计数。
- 连接后自动查询 `0x0B`（固件）与 `0x0F`（产品身份），显示 `V150ES · 台架工程版 · hw V3.2`。
- 通用设备扫描、官方 GATT 优先、通道手动选择、写入队列、配对处理。
- 未就绪时方向键/ARM/舵机全部禁用；**订阅失败即报错，不假装就绪**。
- 方向键按住连续发 MOTION，松手归零；STOP、ARM/DISARM、舵机滑块、PING。
- 遥测显示转速、VIN、`K1/K2 未装配`、故障名。

## 构建

```powershell
cd android
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

产物 `chen_bot_v1.5.0es.apk`。需要 Android SDK（build-tools 34.0.0、platforms/android-35）与 JDK 17。

## 协议测试（桌面 JVM）

```powershell
javac -encoding UTF-8 -d ..\build\javatest src\com\chenbot\remote\Protocol.java test\com\chenbot\remote\ProtocolVectorTest.java
java -cp ..\build\javatest com.chenbot.remote.ProtocolVectorTest ..\pc_host\vectors.txt
```

文档：[`../docs/ANDROID.md`](../docs/ANDROID.md)
