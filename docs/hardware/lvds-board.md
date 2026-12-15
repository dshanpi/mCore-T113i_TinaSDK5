# 2026-12-07 旧 LVDS 底板

本页适用历史记录中的 **2026-12-07 底板＋T113-i 核心板＋512 MiB SPI NAND＋AUO M238HVN03.3**。该组合使用双路 LVDS 和实测的外置背光驱动，资料保留在 [历史 LVDS 分支](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/m238-drive-r9-lvds)。

它与 TEST PLUS V1.1 的显示、调试口和存储目标不同。板名未在现有资料中给出更完整的产品型号；请用日期版本、实物接口和走线共同核对，不能仅凭外观相似使用以下表格。

## 显示连接器

J3 为底板上的核心板焊盘，U15 为屏座。实测可用的排线采用**上接触面**，屏端为反序映射。先认连接器 1 脚，再用通断档核对方向。表中所有成对数字均为 **正端 / 负端**。

| LVDS 信号 | T113i 引脚 | J3 脚号 | U15 脚号 | 屏端脚号 |
|---|---|---|---|---|
| LVDS0 数据 0 | PD0 / PD1 | 38 / 37 | 29 / 30 | 2 / 1 |
| LVDS0 数据 1 | PD2 / PD3 | 40 / 39 | 27 / 28 | 4 / 3 |
| LVDS0 数据 2 | PD4 / PD5 | 42 / 41 | 25 / 26 | 6 / 5 |
| LVDS0 时钟 | PD6 / PD7 | 44 / 43 | 22 / 23 | 9 / 8 |
| LVDS0 数据 3 | PD8 / PD9 | 46 / 45 | 20 / 21 | 11 / 10 |
| LVDS1 数据 0 | PD10 / PD11 | 25 / 26 | 18 / 19 | 13 / 12 |
| LVDS1 数据 1 | PD12 / PD13 | 27 / 28 | 15 / 16 | 16 / 15 |
| LVDS1 数据 2 | PD14 / PD15 | 29 / 33 | 12 / 13 | 19 / 18 |
| LVDS1 时钟 | PD16 / PD17 | 32 / 31 | 10 / 11 | 21 / 20 |
| LVDS1 数据 3 | PD18 / PD19 | 30 / 35 | 8 / 9 | 23 / 22 |

U15 的 1、2、3 脚经 L1 接屏逻辑电源 5 V，对应屏端 30、29、28 脚；U15 的 14、17、24 脚接地。这里的 5 V 是该旧板的屏逻辑供电记录，不是其他屏幕或底板的通用供电值。

双路 LVDS 占用 PD0～PD19，工作时选择 MUX 3，SPI1 因而禁用。PCB 的部分网络名沿用 DSI 别名，实际信号应按上表的 LVDS 功能辨认。

## 背光与 PD22

旧板的 **PD22 → J3.34** 为 PWM7，MUX 5、1 kHz、正常极性；板载走线经 R75、R58 到 OB3350 第 8 脚。历史记录确认该旧板 PD22 专用于背光，CPU 调压不占用 PWM7。

历史 R6 最终配置为 `lcd_backlight=0`，实际点亮使用外置背光驱动。因此，已点亮记录不能作为板载背光驱动已验收的证明。当前 TEST PLUS HDMI 系统禁用 PWM7，不能直接继承这套接法。

## 调试、存储与无线信号

| 接口 | 引脚与连接 | 说明 |
|---|---|---|
| DEBUG1 | 2 脚 PB6 TX、3 脚 PB7 RX、4 脚 GND | UART3 / `ttyS3`，115200 8N1；模块 RX 接 2、TX 接 3、GND 接 4，模块电源脚留空 |
| UART0 | PB8 TX / PB9 RX | 历史配置中的其他串口，不等于 DEBUG1 |
| UART2 | PB0 TX / PB1 RX | 引脚分配记录 |
| SPI0 NAND | PC2 CLK、PC3 CS、PC4 IO0、PC5 IO1、PC6 IO2、PC7 IO3 | 目标 512 MiB NAND；共用 PC 引脚的 SDC2 禁用 |
| TF / SDC0 | PF0 D1、PF1 D0、PF2 CLK、PF3 CMD、PF4 D3、PF5 D2；PF6 检卡 | 引脚分配不代表完成卡启动或读写验收 |
| Wi-Fi SDIO | PG0 CLK、PG1 CMD、PG2 D0、PG3 D1、PG4 D2、PG5 D3 | SDC1 |
| Wi-Fi 控制 | PB12 / PG10 | REG_ON / HOST_WAKE |
| 蓝牙 UART1 | PG6 TX、PG7 RX、PG8 RTS、PG9 CTS | 含流控 |
| 蓝牙控制 | PG16 / PG17 / PG18 | BT_WAKE / HOST_WAKE / RST |
| 低频时钟 | PG11 | CLK_FANOUT1 |
| U16 USB | USB0 Device | 接电脑用于 FEL 或调试；不是 USB Host 接收盒插口 |
| USB1 Host 信号 | J3.83 / J3.84 | 历史底板未布到可直接插接收盒的 Host 口 |

旧板下载按键为 K1 / K2：按住 K1，短按并松开 K2，再松开 K1。它们与 TEST PLUS 的 FEL1 / AP_RST1 命名不同。历史 DTS 中 GMAC、CSI 和电阻触摸控制器禁用，不能沿用 TEST PLUS 的以太网验收结论。

## 对应系统与资料

应用场景：[工业 HMI 的 LVDS 显示基础](../scenarios/hmi.md)。现有资料用于显示适配，不代表已经交付完整工业 HMI。

[历史 LVDS 系统](../systems/lvds/index.md) 汇总镜像与开发入口。[M238HVN03.3 屏幕](m238hvn03.md) 给出显示配置与背光时序。历史 LVDS R6 已有开机、Qt 和视频记录；Dshan Drive R9 完成的是重封装与模拟测试，实体板启动和手机端到端仍未验收，两者也不等同于 HDMI R6。

接线来源为 [R6 原始补丁中的硬件记录](../../patches/0001-m238-dual-lvds-r6.patch) 和 [历史分支 README](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/feature/m238-drive-r9-lvds/README.md)。另见 [历史实测记录](../../meta/build-validation.md)、[旧版投屏说明](../projection.md) 与 [迁移到 HDMI 的核对项](../lt9611-handoff.md)。
