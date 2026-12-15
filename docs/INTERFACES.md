# 接口与引脚

适用：mCore-T113i＋TEST PLUS V1.1＋LT9611 HDMI。以对应硬件修订、[board.dts](../overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts) 和实际接线为准。以下为当前已记录的映射，未列出连接器针脚的接口不应仅凭表格猜测排针位置。

## 显示与控制

| 接口 | SoC 引脚或信号 | 当前用途 |
|---|---|---|
| J9 DSI D0 | PD0 / PD1 | D0 P / N |
| J9 DSI D1 | PD2 / PD3 | D1 P / N |
| J9 DSI CLK | PD4 / PD5 | CLK P / N |
| J9 DSI D2 | PD6 / PD7 | D2 P / N |
| J9 DSI D3 | PD8 / PD9 | D3 P / N |
| LT9611 I²C | PD20 / PD21 | TWI2 SCL / SDA，100 kHz，地址 `0x3b` |
| LT9611 RESET | PE17，J9.29 | 低有效复位 |
| LT9611 INT | PB10 | 中断连接，本版初始化不依赖该中断 |

显示时序：HT 2200、HBP 192、HSPW 44；VT 1125、VBP 41、VSPW 5。它们属于当前固定 1080p 模式，不是所有 HDMI 显示器的自动模式协商结果。

## 调试、存储与扩展

| 接口 | 引脚 | 说明 |
|---|---|---|
| UART0 | PB8 TX / PB9 RX | Linux `ttyS0`，115200 8N1，3.3 V 电平 |
| UART2 | PB0 TX / PB1 RX | 外设功能未验收 |
| UART3 | PB6 TX / PB7 RX | 外设功能未验收 |
| SPI0 NAND | PC2～PC7 | CLK、CS、IO0～3；当前 24 MHz 单线读写配置 |
| SPI1 | PD10 CS / PD11 CLK / PD12 MOSI / PD13 MISO | `spidev1.0`，外接设备未验收 |
| TF / SDC0 | PF0～PF5 | D1、D0、CLK、CMD、D3、D2 |
| TF 检卡 | PF6 | 当前 TF 功能未验收 |
| LED2/5/6/7 | PD15～PD18 | 低有效 |
| USB Device | USB0，底板 USB3 下载口 | FEL 下载；R6 ADB 默认关闭且维护模式有已知断连问题 |
| USB Host | USB1 | 本地界面可接键盘、鼠标 |

串口只连接 GND、板 TX→模块 RX、板 RX←模块 TX。模块使用 3.3 V 逻辑电平，电源针不连接；串口和 USB 可能形成反向供电路径，验证彻底断电时应核对这些外接连接。

## 网络

| 接口 | 引脚 | 说明 |
|---|---|---|
| Wi-Fi SDIO | PG0～PG5 | SDC1 |
| Wi-Fi 控制 | PB12 / PG10 | REG_ON / HOST_WAKE |
| 蓝牙 UART1 | PG6～PG9 | 含流控 |
| 蓝牙控制 | PG16 / PG17 / PG18 | BT_WAKE / HOST_WAKE / RST |
| 低频时钟 | PG11 | CLK_FANOUT1 |
| 以太网 | PE0～PE15 | GMAC0 RGMII 和管理接口 |
| 以太网复位 | PE16 | RTL8211F 复位 |

## 扬声器

LINEOUTLP/LN 与 LINEOUTRP/RN 为专用模拟管脚，接底板 U1/U16 AW8010 的差分输入。功放 SHUTDOWN# 由硬件上拉，本版没有 GPIO 功放使能。

**J4/J5 的 1、2 脚分别为该路扬声器正、负端。扬声器负端不是 GND，不要把两路负端并接到地。** 本版声音走底板功放；HDMI 只有视频。扬声器阻抗和功率请按该底板对应设计选用。

继续阅读：[安装与使用](INSTALL.md) · [无线与音频开发记录](wireless.md)。
