# CarPlay 车载娱乐

先看底板上方的 **J9 / MIPI DSI** 插座。两套方案都用同一块 TEST PLUS V1.1，区别在于排线另一头接什么。更换屏幕前先断电，换好后还要匹配相应镜像。

| 排线另一端 | 系统和操作方式 | 从哪里开始 |
|---|---|---|
| [D320 触摸屏模组 P1](../hardware/d320fpc2403.md) | [D320 触摸屏 CarPlay](../systems/d320-carplay/index.md) · 3.2 英寸，1024 × 768，直接触控 | [R4 已装机自检](../systems/d320-carplay/quickstart.md) · 本地调试版，未公开发布 |
| [LT9611 模块 J2](../hardware/lt9611.md) | [HDMI CarPlay](../systems/hdmi-carplay/index.md) · 外接 HDMI 显示器 | [R6 预发布下载](../systems/hdmi-carplay/downloads.md) · 有配套镜像和 SDK |

## 准备共用硬件

- [mCore-T113iW 核心板](../hardware/mcore-t113i.md)，512 MiB DRAM、W25N02KV 256 MiB SPI NAND。
- [TEST PLUS V1.1 底板](../hardware/test-plus-v11.md)和匹配的 12 V 电源。需要烧录时准备 USB 数据线，需要看日志时准备 UART0 调试转接器。
- 要测试模拟音频，在断电时把匹配的扬声器接到底板 J4 或 J5。
- 真实无线连接需要支持 CarPlay 的 iPhone，开启 Wi-Fi、蓝牙和 Siri。先确认演示板已独立完成设备身份配置，干净镜像不带证书、私钥和配对数据。

## 想做一台带触摸的小车机

1. 对照 [D320 接线图](../systems/d320-carplay/wiring.md)装好屏幕。已预装的板子直接上电，不需要先刷机。
2. 如果没有系统，先查 [R4 文件状态](../systems/d320-carplay/downloads.md)。拿到匹配文件后按 [SPI NAND 烧录](../systems/d320-carplay/install.md)操作。
3. [不接手机检查显示与触摸](../systems/d320-carplay/quickstart.md)，再按 [无线连接教程](../systems/d320-carplay/use.md)验证手机。
4. 需要更改屏参或界面时，从 [D320 开发入门](../systems/d320-carplay/development.md)开始。

R4 已验证屏幕与本地视频输出，手机会话和真实触控还需在这一版复验。先前 R2a 的连接演示见 [各版本记录](../systems/d320-carplay/validation.md)。

## 想用桌上的 HDMI 显示器

按 [接线](../systems/hdmi-carplay/wiring.md) → [下载](../systems/hdmi-carplay/downloads.md) → [烧录](../systems/hdmi-carplay/install.md) → [功能检查](../systems/hdmi-carplay/quickstart.md) → [手机连接](../systems/hdmi-carplay/use.md) 的顺序操作。开发入口见 [HDMI SDK 教程](../systems/hdmi-carplay/development.md)。

HDMI 线只传视频，播放声音使用底板功放。普通 HDMI 屏没有触摸输入，鼠标到手机画布的映射尚未验收。R6 的手机画面、音频复测及独立冷启动状态见 [R6 记录](../demo-r6.md)。
