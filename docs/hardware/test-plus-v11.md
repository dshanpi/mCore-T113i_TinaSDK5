# TEST PLUS V1.1 底板

[官方 DevKit 原理图及页码索引](resources.md#devkit-底板原理图) · [核心板 140P 引脚查询](mcore-t113i/pinout.md)

本页适用 **TEST PLUS V1.1＋mCore-T113i**。D320 直连屏和 HDMI 方案共用 J9，按所接模组选用对应镜像。当前 HDMI 系统使用 512 MiB DRAM、W25N02KV 256 MiB SPI NAND 和 HDMI_LT9611_V10 模块；旧 LVDS 底板的 J3、U15、DEBUG1 接线不适用于本页。

## 主板实物

<div data-hardware-explorer="devkit"></div>

图中主板丝印为 **mCore-T113iW DevKit V1.1**，中部已经焊接核心板。本文按配套 **TEST PLUS V1.1** 原理图位号说明接口；照片中尚未连接 LT9611 模块。点击框选接口查看说明，使用“＋”放大定位，或“查看原图”打开原始大图。

按上图朝向，常用接口的位置如下：

| 照片中的位置与丝印 | 本文档位号 | 用途 |
|---|---|---|
| 上边缘中间，`MIPI DSI` 的 30 芯插座 | J9 | 接 D320 模组 P1 或 LT9611 模块 J2 |
| 左侧中部 Type-C，`USB OTG+UART0` | USB3 | FEL 下载；SBU 引脚同时引出 UART0 |
| 左侧上方 Type-A | USB1 | USB Host 外设 |
| 下边缘偏左，`DC IN` | DC1 | 标称 12 V 电源输入 |
| 下边缘中间，`SWITCH` | SW3 | 主电源开关 |
| 下部两个按键，左 `RESET`、右 `FEL` | AP_RST1 / FEL1 | 复位与进入下载模式 |
| 上边缘左侧与左侧中部的两个白色 `Speaker` 插座 | J4 / J5 | 两路扬声器输出，具体脚序见下文 |
| 左下 `TF Card`、右下 `Ethernet` | TF 卡槽 / 以太网口 | 存储卡和有线网络 |

## 底板提供的连接

| 部分 | 当前记录 |
|---|---|
| 显示 | J9 MIPI DSI，连接 D320 模组 P1 或 LT9611 模块 J2 / Port A |
| 供电 | DC1 标称 12 V 直流输入，SW3 为电源开关 |
| 下载 | USB3 Type-C 为 USB0 Device 下载口；FEL1 与 AP_RST1 用于进入 FEL |
| USB 外设 | USB1 Type-A Host，可用于本地界面的键盘和鼠标 |
| 无线 | AIC8800D80，SDIO Wi-Fi 与 UART 蓝牙 |
| 以太网 | RTL8211F PHY，RGMII |
| 音频 | U1/U16 两路 AW8010 功放，J4/J5 扬声器输出 |
| 扩展 | UART2、UART3、SPI1、TF / SDC0、LED2/5/6/7 |

## DC1 供电

[TEST PLUS V1.1 原理图第 3 页](../public/hardware/test-plus-v11.pdf#page=3)给出的输入为 **DC1，标称 12 V 直流**，插座型号为 `DC-044A-A200`。图中 DC1 **1 脚接 `VIN_12V` 正极，2、3 脚接 GND**；经 SW3 接入 `VDD_12V`，再降压产生板上 5 V 和 3.3 V。

使用与 DC1 插座和上述极性匹配的电源。此处确认的是原理图标称输入，不是宽压范围或电源电流额定值；插头尺寸、电流余量和功放额定功率仍需按实际配件规格核对。USB3 的 `VBUS` 与 DC1 的 `VIN_12V` 是不同网络，不能把下载 USB 线当作本组合的 12 V 主电源。

## J9 显示接口

**J9 只能选一路。** 接 [D320 触摸屏](d320fpc2403.md) 时按用途查看 [KVM Display 接线图](../systems/kvm-display/wiring.md)或 [CarPlay 接线图](../systems/d320-carplay/wiring.md)。下面表格的控制脚用途以 LT9611 为例，两种接法的差异如下。

| J9 | D320 直连屏 R4 | LT9611 HDMI R6 |
|---|---|---|
| 17、18 | PD19 液晶复位、PB11 背光 PWM2 | 不用作桥片复位和背光 |
| 26、27 | TWI2 连接 GT9xx，地址 `0x5d` | TWI2 连接 LT9611，地址 `0x3b` |
| 28、29 | PB10 触摸中断、PE17 触摸复位 | 桥片中断与复位 |

J9 为 **30 芯、0.5 mm 间距 FPC 连接器**，原理图另标 31、32 为接地固定脚。以下按[底板原理图第 6 页](../public/hardware/test-plus-v11.pdf#page=6)列全连接器编号；底板 J9 与 LT9611 J2 的同号脚信号对应。

| J9 脚号 | 信号 | T113i 引脚或用途 |
|---|---|---|
| 1、4、7、10、13、16、22、30 | GND | 信号地 |
| 2 / 3 | DSI CLK N / P | PD5 / PD4 |
| 5 / 6 | DSI D0 N / P | PD1 / PD0 |
| 8 / 9 | DSI D1 N / P | PD3 / PD2 |
| 11 / 12 | DSI D2 N / P | PD7 / PD6 |
| 14 / 15 | DSI D3 N / P | PD9 / PD8 |
| 17 | LCD_RESET | LT9611 模块未使用此脚复位 |
| 18 | LCD_PWM | 本 HDMI 系统未使用 |
| 19、20、21 | VCC_5V | 向模块提供 5 V |
| 23、24、25 | VCC_3V3 | 向模块提供 3.3 V |
| 26 / 27 | RPI_SCL / RPI_SDA | PD20 / PD21，TWI2，100 kHz，LT9611 地址 `0x3b` |
| 28 | CTP_INT | PB10，接模块中断；当前初始化不依赖该中断 |
| 29 | CTP_RST | PE17，接模块 LT9611 低有效复位 |
| 31、32 | GND | 连接器固定脚，不是排线的第 31、32 芯 |

**LT9611 使用 J9.29 的 CTP_RST，不是 J9.17 的 LCD_RESET。** 模块内通过电平转换将该信号接到桥片 `HDMI_RSTN`。接线前断电，核对两端 1 脚和导通关系；原理图未确定成品排线的同面或异面接触形式，不据此猜测排线方向。继续阅读 [LT9611 模块资料](lt9611.md) 和 [HDMI 接线教程](../systems/hdmi-carplay/wiring.md)。

**PD22 的用途按底板区分。** 旧 LVDS 底板使用 PD22 / PWM7 控制背光；当前 TEST PLUS HDMI 设备树设置 `lcd_pwm_used=0`，并禁用 PWM7，因此没有使用这个脚控制 HDMI 屏幕背光。当前软件配置不能代替新底板的物理走线确认，也不能据此把 PD22 当作任意外设的空闲脚。

## 调试、下载与扩展接口

| 接口 | 引脚或连接位置 | 使用说明 |
|---|---|---|
| UART0 | USB3 的 A8 / SBU1 为 TX，B8 / SBU2 为 RX；SoC 为 PB8 / PB9 | Linux `ttyS0`，115200 8N1，3.3 V 逻辑电平 |
| UART2 | PB0 TX / PB1 RX | 当前系统已枚举，外接设备未验收 |
| UART3 | PB6 TX / PB7 RX | 当前系统已枚举，外接设备未验收 |
| SPI1 | PD10 CS / PD11 CLK / PD12 MOSI / PD13 MISO | `spidev1.0`，外接设备未验收 |
| TF / SDC0 | PF0 D1、PF1 D0、PF2 CLK、PF3 CMD、PF4 D3、PF5 D2 | 当前 HDMI 镜像的启动与读写未验收 |
| TF 检卡 | PF6 | 卡检测 |
| LED2/5/6/7 | PD15～PD18 | 低有效 |
| USB Device | USB0，底板 USB3 Type-C 下载口 | FEL 烧录；R6 默认关闭 ADB，维护模式有已知断连问题 |
| USB Host | USB1 Type-A | 本地界面键鼠输入；实体鼠标尚未映射到 CarPlay 手机画布 |

[原理图第 4 页](../public/hardware/test-plus-v11.pdf#page=4)把 UART0 引到 **USB3 Type-C 的 SBU 引脚**，没有画出独立的三针 UART0 插座或板载 USB 转串口芯片。普通 USB 数据线只用于 USB0 下载，不会自动产生 UART0 串口；调试需要能正确引出 SBU1、SBU2、GND 的匹配转接板或线缆，再连接 3.3 V USB 串口模块。

| USB3 板端连接 | 接 USB 串口模块 |
|---|---|
| A8 / SBU1 / UART0_TX | RX |
| B8 / SBU2 / UART0_RX | TX |
| GND（A1/B12、B1/A12） | GND |

按转接件实际引出的网络核对 TX、RX，不以插头朝向猜测。串口模块的电源针留空；需要同时烧录和读串口时，转接件还需保持 USB0 D+/D− 下载通道。需要确认彻底断电时，也要核对串口与 USB 是否存在反向供电路径。

进入 FEL 的按键顺序是：按住 FEL1，短按并松开 AP_RST1，再松开 FEL1。按用途选择 [D320 KVM Display](../systems/kvm-display/install.md)、[D320 CarPlay](../systems/d320-carplay/install.md) 或 [HDMI CarPlay](../systems/hdmi-carplay/index.md) 的烧录步骤。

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

[无线 HDMI 接收屏](../scenarios/kvm-display/index.md)使用 [KVM Display R2](../systems/kvm-display/index.md)，由 J4、J5 分别输出两路声音。

应用场景：[CarPlay 车载娱乐](../scenarios/carplay.md)。对应教程：[HDMI / CarPlay 系统](../systems/hdmi-carplay/index.md)；技术记录：[无线与音频](../wireless.md)。

硬件来源为 [TEST PLUS V1.1 原理图](../public/hardware/test-plus-v11.pdf)（2026-08-01，7 页）：第 2 页扬声器、第 3 页电源、第 4 页 USB/串口/按键、第 5 页核心板连接、第 6 页 J9、第 7 页以太网。SoC 映射另对照 [原接口记录（固定提交）](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/6816349b0a69adc2f2e78a38390aa7e1c594f41a/docs/INTERFACES.md) 和 [当前板级设备树](../../overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts)。
