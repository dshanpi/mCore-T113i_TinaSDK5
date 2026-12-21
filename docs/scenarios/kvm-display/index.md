# 无线 HDMI 接收屏

电脑接在 A133 DsKVM 的 HDMI IN，D320 接在另一端的 T113i。把接收板放在需要观察画面的位置，就能在屏幕上看到电脑输出和链路状态，用底板扬声器听声音。两块板直接建立无线私有组，图传接口不分配 IP 地址。

## 准备两端

| 位置 | 硬件和系统 | 先确认什么 |
|---|---|---|
| 电脑旁 | 电脑 HDMI 输出、HDMI 线、[A133 DsKVM](https://github.com/dshanpi/DsKVM)、AIC8800D80 SDIO 和天线 | 已有可用的本机媒体拉流接口，HDMI 采集正常，无线口可专用于图传 |
| 显示端 | [mCore-T113iW](../../hardware/mcore-t113i.md)、[TEST PLUS V1.1](../../hardware/test-plus-v11.md)、[D320 模组](../../hardware/d320fpc2403.md)、AIC8800D80 SDIO 和天线 | 512 MiB DRAM、W25N02KV 256 MiB SPI NAND，屏幕接 J9。喇叭接 J4、J5 |
| 配置电脑 | USB 下载线、UART0 调试转接器、可安全传递两板配置的介质或维护通道 | 有可信 Linux 环境生成新的配对资料。不要公开配对文件 |

## 选择软件

[KVM Display R2](../../systems/kvm-display/index.md) 提供接收镜像、应用和配套差异 SDK。A133 继续使用兼容的 DsKVM 系统。接收镜像单独占用 T113i 的 NAND，原有系统和身份需要预先备份。

- **只有接收板**也可以先[连接屏幕](../../systems/kvm-display/wiring.md)并做[本地音视频检查](../../systems/kvm-display/quickstart.md)。
- **已有两板**按[上手教程](../../systems/kvm-display/first-run.md)接线、烧录、听左右声道并完成首次配对。已经登记过的设备可直接查看[双板启动步骤](../../systems/kvm-display/use.md)。
- **需要低延迟远控**时注意当前限制。R2 暂无键鼠回传，实测的应用在弱信号下仍有停顿，额外缓冲也会增加延迟。详见[验证范围](../../systems/kvm-display/validation.md)。
