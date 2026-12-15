# TEST PLUS V1.1 底板

本页适用 **TEST PLUS V1.1＋mCore-T113i**。当前 HDMI 系统使用 512 MiB DRAM、W25N02KV 256 MiB SPI NAND 和 HDMI_LT9611_V10 模块；旧 LVDS 底板的 J3、U15、DEBUG1 接线不适用于本页。

## 底板提供的连接

| 部分 | 当前记录 |
|---|---|
| 显示 | J9 MIPI DSI，连接 LT9611 模块的 J2 / Port A |
| 下载 | USB3 为 USB0 Device 下载口；FEL1 与 AP_RST1 用于进入 FEL |
| USB 外设 | USB1 Host，可用于本地界面的键盘和鼠标 |
| 无线 | AIC8800D80，SDIO Wi-Fi 与 UART 蓝牙 |
| 以太网 | RTL8211F PHY，RGMII |
| 音频 | U1/U16 两路 AW8010 功放，J4/J5 扬声器输出 |
| 扩展 | UART2、UART3、SPI1、TF / SDC0、LED2/5/6/7 |

供电额定范围、尺寸和功放额定功率尚未在本仓库中核验。使用与该底板匹配的电源，并按对应硬件修订的原理图核对连接器方向。

## J9 显示接口

| 信号 | T113i 引脚 | 用途 |
|---|---|---|
| DSI D0 P / N | PD0 / PD1 | 第 0 数据对 |
| DSI D1 P / N | PD2 / PD3 | 第 1 数据对 |
| DSI CLK P / N | PD4 / PD5 | 时钟对 |
| DSI D2 P / N | PD6 / PD7 | 第 2 数据对 |
| DSI D3 P / N | PD8 / PD9 | 第 3 数据对 |
| TWI2 SCL / SDA | PD20 / PD21 | LT9611 控制，100 kHz，地址 `0x3b` |
| LT9611 RESET | PE17，J9.29 | 低有效复位 |
| LT9611 INT | PB10 | 中断连接；当前初始化不依赖该中断 |

除 J9.29 外，上表给出的是 SoC 信号映射，不是完整 J9 针脚排列。连接模块时继续阅读 [LT9611 模块资料](lt9611.md) 和 [HDMI 接线教程](../systems/hdmi-carplay/wiring.md)。

**PD22 的用途按底板区分。** 旧 LVDS 底板使用 PD22 / PWM7 控制背光；当前 TEST PLUS HDMI 设备树设置 `lcd_pwm_used=0`，并禁用 PWM7，因此没有使用这个脚控制 HDMI 屏幕背光。当前软件配置不能代替新底板的物理走线确认，也不能据此把 PD22 当作任意外设的空闲脚。

## 调试、下载与扩展接口

| 接口 | 引脚或连接位置 | 使用说明 |
|---|---|---|
| UART0 | PB8 TX / PB9 RX | Linux `ttyS0`，115200 8N1，3.3 V 逻辑电平 |
| UART2 | PB0 TX / PB1 RX | 当前系统已枚举，外接设备未验收 |
| UART3 | PB6 TX / PB7 RX | 当前系统已枚举，外接设备未验收 |
| SPI1 | PD10 CS / PD11 CLK / PD12 MOSI / PD13 MISO | `spidev1.0`，外接设备未验收 |
| TF / SDC0 | PF0 D1、PF1 D0、PF2 CLK、PF3 CMD、PF4 D3、PF5 D2 | 当前 HDMI 镜像的启动与读写未验收 |
| TF 检卡 | PF6 | 卡检测 |
| LED2/5/6/7 | PD15～PD18 | 低有效 |
| USB Device | USB0，底板 USB3 下载口 | FEL 烧录；R6 默认关闭 ADB，维护模式有已知断连问题 |
| USB Host | USB1 | 本地界面键鼠输入；实体鼠标尚未映射到 CarPlay 手机画布 |

串口连接 GND、板 TX→串口模块 RX、板 RX←串口模块 TX。使用 3.3 V 逻辑电平，模块电源针留空。需要确认彻底断电时，也要核对串口与 USB 是否存在反向供电路径。

进入 FEL 的按键顺序是：按住 FEL1，短按并松开 AP_RST1，再松开 FEL1。完整下载和烧录步骤见 [HDMI 系统](../systems/hdmi-carplay/index.md)。

## 网络接口

| 接口 | T113i 引脚 | 信号 |
|---|---|---|
| Wi-Fi SDIO | PG0～PG5 | SDC1 |
| Wi-Fi 控制 | PB12 / PG10 | REG_ON / HOST_WAKE |
| 蓝牙 UART1 | PG6～PG9 | 串口及流控 |
| 蓝牙控制 | PG16 / PG17 / PG18 | BT_WAKE / HOST_WAKE / RST |
| 低频时钟 | PG11 | CLK_FANOUT1 |
| 以太网 | PE0～PE15 | GMAC0 RGMII 与管理接口 |
| PHY 复位 | PE16 | RTL8211F 复位 |

当前资料记录了热点与发现功能；以太网曾出现 1 Gbps 链路，但稳定性尚未验收。详细功能状态以所选系统版本为准。

## J4/J5 扬声器

核心板的专用模拟管脚 `LINEOUTLP/LN` 和 `LINEOUTRP/RN` 分别接 U1/U16 AW8010 的差分输入。功放 `SHUTDOWN#` 由硬件上拉，当前系统没有配置 GPIO 功放使能。

| 连接器 | 1 脚 | 2 脚 |
|---|---|---|
| J4 | 该路扬声器正端 | 该路扬声器负端 |
| J5 | 该路扬声器正端 | 该路扬声器负端 |

**扬声器负端不是 GND，不要把两路负端并接到地。** 阻抗和功率按底板设计选用。当前 HDMI 系统的声音由这些功放输出，HDMI 只传视频。

应用场景：[CarPlay 车载娱乐](../scenarios/carplay.md)。对应教程：[HDMI / CarPlay 系统](../systems/hdmi-carplay/index.md)；技术记录：[无线与音频](../wireless.md)。

引脚来源为 [原接口记录（固定提交）](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/6816349b0a69adc2f2e78a38390aa7e1c594f41a/docs/INTERFACES.md) 和 [当前板级设备树](../../overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts)。
