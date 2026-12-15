# 烧录 HDMI R6

本教程将 R6-DEMO 整机镜像写入 TEST PLUS V1.1 的 **W25N02KV 256 MiB SPI NAND**。开始前完成 [接线](wiring.md)，准备电脑、下载 USB 线、对应板端电源和 [LYNX Imager](https://github.com/dshanpi/lynx-imager/releases)。建议全程连接 3.3 V 调试串口。

## 1. 准备电脑工具并校验镜像

从 [LYNX Imager Releases](https://github.com/dshanpi/lynx-imager/releases) 选择电脑操作系统对应的安装包，并按该版本说明安装。启动 LYNX 后再接入底板下载口；程序能够打开不代表 USB 下载驱动已经可用，下面必须实际看到 FEL 设备后才能继续。本教程不预设你电脑的 COM 号、USB 端口号或旧工位的设备绑定。

从 [R6 下载页](downloads.md) 进入同版本 Release，下载 `T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img` 和 `SHA256SUMS`。用于烧录的是 `.img`，SDK 的 `.tar.gz` 不能作为镜像写入。

Windows PowerShell：

```powershell
Get-FileHash -Algorithm SHA256 .\T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img
```

Linux：

```sh
sha256sum T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img
```

结果应为：

```text
2f3d07d7ccc882d3dc64ff09e4f46655ef004eb4cd199e99ddc1182643d1d169
```

镜像长度为 `146904064` 字节。校验不一致时重新下载，不进入烧录。

## 2. 备份并进入 FEL

整机烧录会重建分区。先备份需要保留的数据；自己的设备身份和配对数据单独保存在本地，不在公开镜像中。

1. 将电脑的下载 USB 线接到 TEST PLUS 的 **USB3 下载口**，按底板要求供电。
2. 当前系统能启动时，在板端串口依次执行：

   ```sh
   sync
   reboot efex
   ```

3. 当前系统不能启动时，按住 **FEL1**，短按并松开 **AP_RST1**，再松开 FEL1。
4. 在 LYNX Imager 确认已发现 **FEL 下载设备**。若没有发现，先检查 USB3 是否使用数据线、FEL 按键顺序和工具对应版本的 USB 驱动说明；停在这里，不进入写入。串口 COM 在线不等于 FEL 在线。
5. 连接多块设备时，用插拔这块板的下载线确认具体 USB 目标，再绑定当前板与镜像。不要沿用教程作者工位的串口号或 USB 端口号。

本页尚未提供 LYNX 各操作系统的逐屏安装及驱动故障教程；若系统不能识别 FEL，需要先按 LYNX 当前版本说明解决。此缺口记录在 [流程核验](walkthrough-audit.md)，不把“安装了工具”视为下载链路已完成。

## 3. 写入与启动

1. 在烧录工具中选择本版 `.img`，核对目标为当前 TEST PLUS 和 **SPI NAND 256 MiB**。
2. 开始写入，保持电源和下载连接稳定，等待工具报告完成。
3. 让板子重新从 NAND 启动，观察串口与 HDMI。
4. 在串口检查当前版本和演示状态：

   ```sh
   cat /etc/t113-test-release
   t113-test status
   lt9611ctl status
   ```

版本文件应包含 `R6-DEMO` 和构建源码 `9cb64b6`。正常开机进入 Qt 的 CarPlay 连接页，后台准备 5 GHz 热点和蓝牙发现。公开镜像未配置设备身份时，不能据此完成真实手机认证。**写入完成、版本匹配后，下一步是 [启动与功能检查](quickstart.md)**，先检查显示、无线和本地音频。

本版已经验证 FEL / SPI NAND 写入，未验证 PhoenixCard TF 启动卡模式。不要使用 TF 裸写流程替代本教程。

## 4. 区分写入成功与功能验收

R6 已验证写入、首次启动、软件重启、连接页和协议自检。真实手机画面与音频、独立断电冷启动、长期播放还需要对本镜像单独验收。软件 `reboot` 不算独立断电冷启动，旧增量系统的演示结果也不算本镜像验收。

发生问题时优先用串口保留必要的启动信息。R6 默认关闭 ADB；手动开启后仍可能因 USB suspend 断连，不应把 ADB 作为唯一恢复通道。完整版本证据见 [R6 验证记录](../../demo-r6.md)。
