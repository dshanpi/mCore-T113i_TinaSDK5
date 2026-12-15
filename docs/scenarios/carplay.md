# CarPlay 车载娱乐

这个场景使用 HDMI 显示器作为车机演示屏，手机通过 Wi-Fi 与蓝牙连接，音乐从底板扬声器输出。对应的是 **HDMI CarPlay 系统**。

## 准备什么硬件

| 设备 | 用途 |
|---|---|
| [mCore-T113i 核心板](../hardware/mcore-t113i.md) | 本套件使用 512 MiB DRAM、W25N02KV 256 MiB NAND |
| [TEST PLUS V1.1 底板](../hardware/test-plus-v11.md) | 无线、下载、串口及扬声器接口 |
| [LT9611 HDMI 模块](../hardware/lt9611.md) | MIPI DSI 转 HDMI |
| HDMI 显示器、喇叭与匹配电源 | 画面显示与模拟音频输出 |
| iPhone | 开启 Wi-Fi、蓝牙与 Siri，进行实际连接 |

普通 HDMI 显示器没有触摸能力。实体鼠标到手机 CarPlay 触摸的映射尚未验收；本版也不提供 HDMI 音频。

## 选择哪个系统

[HDMI CarPlay 系统手册](../systems/hdmi-carplay/index.md) 对应 TEST PLUS＋LT9611 组合，当前成套下载是 **R6 预发布演示版**。

公开镜像可以启动连接界面、热点和蓝牙发现。新板完成手机认证需要自行在本地配置设备身份；镜像与 SDK 中不包含产品证书、私钥和手机配对数据。

## 按这个顺序开始

1. [核对并连接硬件](../systems/hdmi-carplay/wiring.md)。
2. [下载 R6 镜像与配套 SDK](../systems/hdmi-carplay/downloads.md)。
3. [烧录并首次启动](../systems/hdmi-carplay/install.md)。
4. [连接手机并使用界面](../systems/hdmi-carplay/use.md)。
5. 需要修改时，继续 [SDK 开发教程](../systems/hdmi-carplay/development.md)。

R6 的手机画面与音频现场复测、独立断电冷启动及长期播放尚未验收。具体已测项见 [R6 验证记录](../demo-r6.md)。
