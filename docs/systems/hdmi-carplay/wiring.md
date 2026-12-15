# HDMI 演示接线

适用：mCore-T113i＋TEST PLUS V1.1＋W25N02KV 256 MiB SPI NAND＋HDMI_LT9611_V10。请先核对 [底板版本](../../hardware/test-plus-v11.md) 和 [LT9611 模块](../../hardware/lt9611.md)，所有接线在断电后完成。

## 1. 接 LT9611 与 HDMI 屏

1. 将 TEST PLUS 的 J9 DSI 接口连接到 LT9611 模块的 **Port A** 输入。核对两端连接器的 1 脚和接触面方向，不能仅凭排线颜色判断。
2. 核对四对数据、一对时钟及控制线。下表是当前系统的信号映射，未列出连接器脚号的信号需按对应硬件资料确认。
3. 将 HDMI 线接到显示器，选择对应输入源。当前系统使用固定 1080p 时序，显示器需要支持该模式。

| TEST PLUS 信号 | SoC 引脚 | 接到 LT9611 的信号 |
|---|---|---|
| J9 DSI D0 | PD0 / PD1 | Port A D0 P / N |
| J9 DSI D1 | PD2 / PD3 | Port A D1 P / N |
| J9 DSI CLK | PD4 / PD5 | Port A CLK P / N |
| J9 DSI D2 | PD6 / PD7 | Port A D2 P / N |
| J9 DSI D3 | PD8 / PD9 | Port A D3 P / N |
| TWI2 | PD20 / PD21 | SCL / SDA，地址 `0x3b`，100 kHz |
| J9.29 | PE17 | RESET，低有效 |
| 中断 | PB10 | INT；当前初始化不依赖该中断 |

模块与底板的供电电压、供电插座和排线端序必须按实际硬件修订确认。本教程不把 SoC 信号名当作任意转接板的连接器脚号。

## 2. 接调试串口

串口工具设置为 **115200、8 数据位、无校验、1 停止位**，使用 3.3 V 逻辑电平。

| 板端 UART0 | USB 串口模块 |
|---|---|
| PB8 TX | RX |
| PB9 RX | TX |
| GND | GND |

串口模块的电源针留空，板子使用自己的对应电源。当前控制台是 Linux `ttyS0`；不要沿用旧 LVDS 底板 DEBUG1 / UART3 的接法。外部串口与 USB 可能反向供电，做彻底断电测试时需要同时核对这些连接。

## 3. 接喇叭和本地输入设备

需要音频时，将匹配底板设计的喇叭分别接到 J4、J5。每个接口的 **1 脚为该路扬声器正端，2 脚为负端**。负端不是 GND，两路负端不能并接到地。声音走底板两路 AW8010 功放；HDMI 线只承载本版的视频输出。

USB Host 可接键盘或鼠标，用于本地 Qt 界面。烧录电脑接底板 **USB3 下载口（USB0 Device）**，不要把 USB Host 当作 FEL 下载口。

## 4. 上电后检查显示链路

完成 [镜像烧录](install.md) 后，在串口终端执行：

```sh
lt9611ctl status
cat /sys/class/disp/disp/attr/sys
```

本版 R6 曾读回 LT9611 输入 1920×1080、HPD=1，且实板 framebuffer 为 CarPlay 连接页。若没有画面，依次核对显示器输入源、HDMI 线、模块电源、DSI 接触面和复位线。输出状态正常仍需实际观察屏幕，不能仅凭状态寄存器判定手机投屏成功。

下一步：[烧录与首次启动](install.md) · [连接手机与日常操作](use.md)。
