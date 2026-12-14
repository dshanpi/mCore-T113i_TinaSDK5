# mCore‑T113i TEST PLUS V1.1 · LT9611 HDMI 1080p

本分支 `feature/1080p-hdmi-display` 适用于 512 MiB DRAM、**W25N02KV 256 MiB SPI NAND** 和 HDMI_LT9611_V10。R4 的根分区比 R2 大，重新烧录前备份 UDISK。请勿刷到 128 MiB 设备。旧版 AUO 双路 LVDS 工程保留在 [feature/m238-drive-r9-lvds](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/m238-drive-r9-lvds)。

## 实板验证

| 部分 | 实测与限制 |
|---|---|
| NAND | EF AA 22。内核补充 W25N02KV 型号，SPI0 限定 24 MHz 单线读写。100 MHz 四线配置曾误判奇数块，R2 启动时 UBI 报告 1004 个正常 PEB、0 坏块 |
| HDMI | LT9611 0x3b，ID 0x1702，rev E2。HPD 高，PLL 锁定，EDID 校验通过。已确认 RGB 色条和 Qt。固定视频模式，不包含 HDMI 音频 |
| 显示链路 | Linux LCD0 → DSI 4 lane RGB888 → LT9611 Port A。像素时钟配置 148 MHz，HT 2200、HBP 192、HSPW 44，VT 1125、VBP 41、VSPW 5，约 59.8 Hz |
| 无线 | AIC8800D80 可扫描，5 GHz 36 信道 WPA2 热点可关联，手机取得 DHCP 地址。蓝牙 HCI 启动及扫描成功。长时间连接和速率仍需复测 |
| 无线投屏 | [独立测试程序](docs/wireless.md) 已在 T113i 做加密模拟收发、硬解和坐标回传。**未通过 iPhone CarPlay 认证**。Qt 启动 5 分钟无线发现。实机从 iPhone 可用车辆列表完成蓝牙配对，单独执行 iap-check 收到 0xAA00 证书请求。未接入配件签名，未自动启动媒体接收端 |
| 网络与扩展 | RTL8211F 被识别，日志出现 1 Gbps 及掉线，未验收稳定性。LED 输出可回读，GPADC 可读。UART2/3、SPI1 仅枚举，TF 卡未测。CAN 回环出现 bus-off，模拟音频无有效通路，均未通过 |

## 引脚复用

以 [board.dts](overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts) 和实板 pinctrl 为准。程序目录名沿用旧 SDK 布局。

| 接口 | T113i 引脚 | 用途 |
|---|---|---|
| J9 MIPI DSI | PD0/1、PD2/3、PD4/5、PD6/7、PD8/9 | 分别为 D0、D1、CLK、D2、D3，每对按 P/N 排列 |
| LT9611 控制 | PD20/21、PE17、PB10 | TWI2 SCL/SDA 100 kHz，J9.29 PE17 低有效复位。PB10 为中断线，本版不依赖中断 |
| UART0 | PB8 TX、PB9 RX | 启动和 Linux 控制台 ttyS0，115200 8N1，3.3 V 电平 |
| UART2、UART3 | PB0/1、PB6/7 | 每对 TX/RX |
| SPI0 NAND | PC2～PC7 | CLK、CS、IO0～3，当前仅单线数据 |
| SPI1 | PD10、PD11、PD12、PD13 | CS、CLK、MOSI、MISO，spidev1.0 |
| LED2/5/6/7 | PD15～PD18 | 低有效 |
| TF / SDC0 | PF0～PF5、PF6 | D1、D0、CLK、CMD、D3、D2，PF6 检卡 |
| Wi‑Fi | PG0～PG5、PB12、PG10 | SDC1、REG_ON、HOST_WAKE |
| 蓝牙及低频时钟 | PG6～PG9、PG16/17/18、PG11 | UART1 含流控，BT_WAKE、HOST_WAKE、RST，CLK_FANOUT1 |
| 千兆以太网 | PE0～PE15、PE16 | GMAC0 RGMII 和管理接口，PE16 复位 |
| USB | USB0 Device、USB1 Host | USB3 下载口用于 FEL 或手动开启 ADB，Host 可接键鼠 |

## 构建

使用 Tina 5.1 v1.2 SDK 工作副本。以下脚本会覆盖同路径文件，校验 SHA256 及符号链接。历史补丁集 `patches/series` 仅用于重放旧 LVDS 基线。

```sh
git clone -b feature/1080p-hdmi-display https://github.com/dshanpi/mCore-T113i_TinaSDK5.git
cd mCore-T113i_TinaSDK5
./scripts/apply_overlay.sh /path/to/T113-tina5v1.2-sdk
cd /path/to/T113-tina5v1.2-sdk
./build.sh autoconfig -o buildroot -i t113_i -b dshanpi_mcorew -n default -k linux-5.4
./build.sh bootloader
./build.sh
./build.sh pack
```

目标板名为 `dshanpi_mcorew`，Buildroot 配置为 `sun8iw20p1_testplus_hdmi_defconfig`。R4 使用 380 LEB 根分区，mkfs.ubifs 上限 375。此次实测基于 SDK 增量构建和打包，尚未验证全新 SDK 全量编译。R4 镜像 SHA256 为 `2bbf830b3ea6efeb311948cc5774d5f3f457f66bf00348cb6ad954492d70373c`。R2 已烧录，R4 已打包，应用与启动脚本在 R2 上增量测试。

## 调试

[内核桥接面板](overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/lcd/testplus_lt9611.c) 控制复位及 DSI 时钟。S32lt9611 在视频有效后运行 [lt9611ctl](overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/lt9611ctl.c) 初始化桥片。S99m238lvds 启动 Qt linuxfb，不设置会导致本机 Qt 5.11 崩溃的 HIDECURSOR 变量。

```sh
lt9611ctl status
lt9611ctl edid
cat /sys/class/disp/disp/attr/sys
m238-lvds-test bars
m238-lvds-test normal
/etc/init.d/S99m238lvds restart
m238-control carplay
m238-control home
```

无触摸时使用鼠标或键盘左右键、回车、Esc。无线测试热点需手动开启。ADB 默认关闭，串口执行 `m238-adb` 可临时开启。
