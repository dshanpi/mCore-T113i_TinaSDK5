# mCore-T113i 使用与开发文档

这里提供 mCore-T113i 核心板、底板和配套系统的使用介绍、硬件规格、接口接线及开发说明。先按自己的硬件选择系统，再到该版本的 GitHub Release 下载镜像；需要修改时，在同一个 Release 下载对应的差异化 SDK。

## 从这里开始

| 想做什么 | 入口 |
|---|---|
| 核对核心板、底板和存储型号 | [硬件规格](HARDWARE.md) |
| 查 HDMI、串口、喇叭及其他接口 | [接口与引脚](INTERFACES.md) |
| 烧录并启动 HDMI 演示系统 | [安装与使用](INSTALL.md) |
| 下载镜像和同版本差异化 SDK | [系统下载](CATALOG.md) |
| 修改设备树、驱动或应用 | [使用差异化 SDK 开发](DEVELOPMENT.md) |
| 查看实测范围和已知问题 | [R6 版本与验证记录](demo-r6.md) |

## 当前系统：HDMI 开机演示 R6

适用组合：**mCore-T113i＋TEST PLUS V1.1＋W25N02KV 256 MiB SPI NAND＋LT9611 HDMI 模块**，内存为 512 MiB。开机后自动启动 Qt 连接页面、蓝牙发现和 5 GHz 热点。音频使用底板 J4/J5 功放输出；本版不提供 HDMI 音频。

![R6 实板 framebuffer 截图：开机后的 CarPlay 连接页面](public/images/r6-boot-framebuffer.png)

上图来自 R6 实板的 1920×1080 framebuffer，是开机连接页，**不是手机 CarPlay 投屏画面**。R6 已验证写入、启动、软件重启和协议自检；本版真实手机画面与音频、独立断电冷启动仍待现场验收，因此按预发布版本提供。

公开镜像和差异化 SDK 不含证书、私钥或手机配对记录。未独立配置设备身份的新板可以进入界面、热点和发现流程，但不能完成真实 CarPlay 认证。完整条件见 [安装与使用](INSTALL.md)。

## 其他系统入口

| 系统 | 当前入口与范围 |
|---|---|
| LVDS / M238HVN03 | [历史 LVDS 分支](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/m238-drive-r9-lvds)。使用不同底板和 512 MiB NAND 配置，不能用当前 HDMI 镜像替代 |
| EinkOS / 墨水屏 | [EinkOS 文档站](https://dshanpi.github.io/EinkOS/)。按其文档核对支持板型；不代表本页 TEST PLUS 已完成墨水屏适配 |

后续增加系统时，沿用同样方式：一份对应硬件的使用说明，一个固定版本 Release，镜像与差异化 SDK 成套提供。
