# KVM Display R2 · T113i D320

面向 mCore-T113iW、TEST PLUS V1.1、512 MiB DRAM、W25N02KV 256 MiB SPI NAND、D320FPC2403 及配套转接板。A133 DsKVM 发送，T113i 接收。两块 AIC8800D80 使用 5805 MHz 私有组，图传口不分配 IP。此分支独立于 CarPlay。

**[上手教程 · 从接线到第一帧](docs/first-run.md)** · [在线图文版](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/first-run/) · [系统手册](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/) · [预发布下载](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/kvm-display-r2-20261221) · [构建与开发](GETTING_STARTED.md)

**整机预发布**。R2 由干净输入构建，尚未整机烧录、冷启动或完成长稳验收。开发板临时运行 d81 时，150 秒内视频图层缓冲区切换均值为 59.95 次/秒。后续弱信号突发曾丢 29 帧，声卡出现欠载。D320 物理分辨率为 1024×768，1080p 输入按 1024×576 等比显示。d81 额外预缓冲 220 ms，不能满足端到端 P95 低于 100 ms 的目标。没有键鼠回传。

## 从哪里开始

1. 从同一个预发布下载接收镜像、双端应用包、`release.json` 和 `SHA256SUMS`。Linux 下运行 `sha256sum --ignore-missing -c SHA256SUMS`，确认所需附件均显示 `OK`。需要重新构建时再取差异 SDK。备份原板数据与身份。128 MiB NAND、LT9611、LVDS 板不适用。
2. 断电连接 TEST PLUS J9 到 D320 转接板 P1，屏体接 J1。喇叭用 J4、J5 差分端，负端不可接地。按手册通过 USB3 进入下载模式，用 [LYNX Imager](https://github.com/dshanpi/lynx-imager/releases) 将 IMAGEWTY 镜像写入 SPI NAND。整机写入会覆盖原系统。
3. UART0 使用 3.3 V、115200 8N1。启动后先运行 `kvm-display inspect` 和 `kvm-display selftest`。期望 DSAV dry=1、video=120、audio_decoded=100。用 `kvm-display demo` 查看两秒本地测试图，扬声器会发声。
4. 在受信任的 Linux 电脑解开 `DsKVM_Direct80_R2_Apps.tar.gz`，按包内 [应用说明](apps/README.md) 生成本对设备专用身份。首次启动不会自动配对。接收端先运行 `kvm-display run`，A133 再运行 `sh run.sh`。连接成功前不要启动第二个拉流任务。

## 目录

- `apps/` 包含双端媒体传输、离线配对、接收播放、顶部状态栏、A133 取流和测试代码。
- `app/panel.cpp` 绘制 D320 空闲页，`overlay/` 保留板级配置、设备树、驱动与启动服务。
- `scripts/` 提供镜像封装与根文件系统审计，`tests/` 提供 ARM 模拟烟测和合成码流。
- 差异 SDK 另外包含 `inputs/` 与 `SDK-PAIRING.json`。GitHub 自动生成的源码压缩包缺少这些固定输入。

预览图使用样例数值。左侧速率含链路协议和补发开销，后两项分别为本端收到对端的信号强度。

![D320 顶部状态栏](docs/osd-preview.png)
