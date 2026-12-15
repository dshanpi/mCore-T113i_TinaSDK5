# 安装与使用

适用镜像：HDMI R6-DEMO；适用硬件见 [硬件规格](HARDWARE.md)。本版按预发布提供，真实手机画面与音频、独立断电冷启动和长时间运行仍待本版现场验收。

## 准备

- mCore-T113i、TEST PLUS V1.1，512 MiB 内存、W25N02KV 256 MiB SPI NAND。
- LT9611 HDMI 模块、HDMI 显示器和正确方向的连接线。
- 对应底板电源，以及需要测试音频时接在 J4/J5 的喇叭。
- 电脑、下载 USB 线、[LYNX Imager](https://github.com/dshanpi/lynx-imager/releases)。
- 建议准备 3.3 V 电平串口，115200 8N1；连接方法见 [接口说明](INTERFACES.md)。

先断电接线。确认所有模块供电与共地正确，屏线方向符合连接器实际接触面。不要用串口模块电源针给板供电。

## 下载与校验

在 [R6 Release](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/hdmi-r6-demo-20261214) 下载 `.img` 和校验文件。镜像不是 `.tar.gz` SDK 包；不要混用其他板型的镜像。

Linux 可用 `sha256sum`，Windows PowerShell 可用：

```powershell
Get-FileHash -Algorithm SHA256 .\T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img
```

结果应与 Release 及 [系统下载页](CATALOG.md) 一致。

## 烧录

整机烧录会重建分区。先备份板内需要保留的数据、自己的设备身份和配对数据；这些内容不在公开镜像中。

1. 将下载 USB 接到当前 TEST PLUS 的 USB3 下载口，并给板供电。
2. 已有系统可通过串口执行 `sync`，再执行 `reboot efex`；不能启动时，按住 FEL1，短按并松开 AP_RST1，再松开 FEL1。
3. 在 LYNX 核对目标设备、下载口和 **SPI NAND 256 MiB** 配置，选择本版 `.img` 写入。多块板同时连接时尤其需要核对目标。
4. 等待写入完成，再启动并观察串口与 HDMI。写入成功不等于实际功能已经通过。

本版已通过 FEL / SPI NAND 写入；未验证 PhoenixCard TF 启动卡模式。

## 首次启动应看到什么

HDMI 显示 Qt 的 CarPlay 连接页；后台准备 5 GHz 热点和蓝牙发现。公开镜像不带证书、私钥、热点口令或手机配对记录，因此未独立配置设备身份的新板无法完成真实手机认证。这是私有资产独立配置的边界。

具备自己设备身份的演示板，可在独立本地恢复后使用；不要把恢复了身份的运行板重新导出成公开镜像。

## 连接 iPhone

1. 手机开启 Wi-Fi、蓝牙和 Siri，首次连接保持解锁。
2. 打开「设置 → 通用 → CarPlay 车载」，选择 `T113i-Drive`。
3. 核对 HDMI 与手机显示的六位码，在两端确认；手机出现使用 CarPlay 提示时允许。
4. 等待蓝牙完成无线交接，无需扫码、手动连热点或使用 USB 投屏。

发现窗口为 5 分钟。超时后使用界面的“重新开启蓝牙发现”，或串口执行 `m238-control carplay`。

## 没有触摸屏怎样操作

USB 键鼠用于 Qt 本地界面，串口可执行 `m238-control ok` 确认配对。**实体鼠标尚未映射到手机 CarPlay 画布**；手机画布目前使用 [模拟触摸接口](wireless.md)。不要把本地按钮可点击当作手机端所有应用已支持鼠标操作。

## 检查与维护

```sh
t113-test status
lt9611ctl status
m238-control carplay
```

串口维护可用。R6 默认关闭 ADB，手动开启后存在 USB suspend 断连问题，不应依赖它完成恢复。没有 HDMI 画面时，先核对电源、模块连接和屏线，再保存启动日志；不要将旧板接线表用于新底板。

详细结果与限制见 [R6 版本验证](demo-r6.md)，需要修改系统请看 [差异化 SDK 开发](DEVELOPMENT.md)。
