# mCore‑T113i TEST PLUS V1.1 · LT9611 HDMI 1080p

本分支 `feature/1080p-hdmi-display` 适用于 512 MiB DRAM、**W25N02KV 256 MiB SPI NAND** 和 HDMI_LT9611_V10。R4 的根分区比 R2 大，重新烧录前备份 UDISK。请勿刷到 128 MiB 设备。旧版 AUO 双路 LVDS 工程保留在 [feature/m238-drive-r9-lvds](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/m238-drive-r9-lvds)。

截至 **2026-12-14**，已验证真实 iPhone 无线 CarPlay 的发现、配对、认证、自动加入 5 GHz 热点、1080p HDMI 画面、模拟触摸，以及底板功放音乐播放。当前实板使用 R2 基础系统加增量应用；**旧 R4 镜像不含本轮 CarPlay 修复**。本仓库备份差异源码，不包含产品证书、私钥或手机配对信息。

## 实板验证

| 部分 | 实测与限制 |
|---|---|
| NAND | EF AA 22。内核补充 W25N02KV 型号，SPI0 限定 24 MHz 单线读写。100 MHz 四线配置曾误判奇数块，R2 启动时 UBI 报告 1004 个正常 PEB、0 坏块 |
| HDMI | LT9611 0x3b，ID 0x1702，rev E2。HPD 高，PLL 锁定，EDID 校验通过。已确认 RGB 色条和 Qt。固定视频模式，不包含 HDMI 音频 |
| 显示链路 | Linux LCD0 → DSI 4 lane RGB888 → LT9611 Port A。像素时钟配置 148 MHz，HT 2200、HBP 192、HSPW 44，VT 1125、VBP 41、VSPW 5，约 59.8 Hz |
| 无线 | AIC8800D80 可扫描，5 GHz 36 信道 WPA2 热点可关联，手机取得 DHCP 地址。蓝牙 HCI 启动及扫描成功。长时间连接和速率仍需复测 |
| 无线 CarPlay | 真实手机认证、5 GHz 自动入网和 1920×1080 硬解显示已通过；相同 SPS/PPS 导致的闪屏已修复。点击、双向滑动、高德及网易云页面已实测。请求 30 fps，未完成长时间零丢帧验收 |
| 底板音频 | AAC-LC 48 kHz 双声道经 ALSA 差分 LINEOUT、U1/U16 AW8010 输出至 J4/J5。修复起播缓冲后，4500 帧观测中解码错误、欠载、队列丢弃均为 0；现场确认连续正常，另确认现场喇叭问题。HDMI 音频、麦克风、Siri 及多流混音未验收 |
| 网络与扩展 | RTL8211F 被识别，日志出现 1 Gbps 及掉线，未验收稳定性。LED 输出可回读，GPADC 可读。UART2/3、SPI1 仅枚举，TF 卡未测。CAN 回环出现 bus-off；这些未验收外设不因 CarPlay 成功而视为通过 |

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
| 模拟音频 | LINEOUTLP/LN、LINEOUTRP/RN | 专用模拟管脚，接两路 AW8010 差分输入；功放 SHUTDOWN# 硬件上拉，无 GPIO 使能。J4/J5 的 1/2 脚为扬声器正/负端 |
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

Qt 本地界面无触摸时使用鼠标或键盘左右键、回车、Esc；这些输入不等于已经映射到手机 CarPlay 画布。普通 overlay 的无线测试热点需手动开启，ADB 默认关闭，串口执行 `m238-adb` 可临时开启。**R5-TEST 镜像**带 `/etc/t113-test-mode` 标记，会自动开启测试热点和 ADB，详见下方专用测试固件。

## 无线 CarPlay 使用

1. 按正常方式启动底板、HDMI 和喇叭。模拟音频由 `S47testplus-audio` 配置，Qt 由 `S99m238lvds` 启动。
2. 普通 overlay 或当前 R2 增量系统需执行一次 `t113-hotspot start`；R5-TEST 镜像已配置开机自动执行。热点使用随机口令，只提供本地网络。手机连接通过 CarPlay 的蓝牙交接完成，无需扫码或 USB 投屏。
3. 执行 `m238-control carplay` 打开发现页面。在 iPhone「设置 → 通用 → CarPlay 车载」选择 `T113i-Drive`，核对 HDMI 与手机显示的六位码，在板端执行 `m238-control ok` 并在手机确认。发现窗口 5 分钟，配对确认窗口 120 秒。
4. 已配对手机通过入站连接自动交给接收端；必要时可按 [无线文档](docs/wireless.md) 主动重连。不要同时启动两个接收端。
5. 无触摸 HDMI 的点击和滑动可通过 `/run/t113-wireless/input` 回传；实体鼠标到 CarPlay 的映射尚未完成，Qt 本地鼠标/键盘操作与之不同。

```sh
# 点击 CarPlay 画布上的坐标；一次完整点击必须按下再松开。
printf '960 540 1\n' > /run/t113-wireless/input
printf '960 540 0\n' > /run/t113-wireless/input
# 状态与音频计数（不要对外发布完整连接日志）
cat /run/t113-wireless/state
grep 'Audio decoded=' /run/t113-wireless/receiver.log | tail -3
cat /proc/asound/card0/pcm0p/sub0/status
```

## 接收程序构建与系统集成

完整 SDK 基础构建之外，须按 [wireless.md](docs/wireless.md#构建) 构建固定版本 AllPlay 接收端。TEST PLUS defconfig 已启用 FAAD2/Opus；升级旧 SDK 配置时也要构建这两个包，不能只依赖以前残留的 staging 库。

`wireless/build.sh` 输出 `t113-wireless` 和 `runtime-lib/`。在后续 SDK rootfs 构建执行 post-build 钩子时，导出 `T113_WIRELESS_BUILD=/absolute/path/to/wireless-build-output`，钩子会将接收端和音频库装入目标根目录。未设置此变量时只构建基础界面和发现程序。也可显式执行：

```sh
sh "$app/wireless/install.sh" "$work/out" "$TARGET_DIR"
```

`TARGET_DIR` 必须是 SDK 的暂存 rootfs；安装完成后仍需执行 SDK 的 rootfs 生成及打包步骤。此安装钩子已做隔离测试，尚未全量构建、重刷验收本次源码的完整镜像。开机音频配置已在当前运行板保存并执行，未为了备份打断播放做冷启动测试。

## 备份与文档

- [本轮版本与验证记录](meta/carplay-20261214.md)：硬件、修复、实测证据、程序哈希和未完成项。
- [无线连接、音频和排障](docs/wireless.md)：配对状态、AAC 缓冲、模拟触摸及依赖。
- [覆盖范围](meta/scope.md)：本分支与旧 LVDS 文档的边界。
- `meta/overlay.sha256`、`overlay-files.tsv`、`overlay-symlinks.tsv`：覆盖文件、权限和校验清单。

提交前执行 `python3 scripts/audit_public.py` 审核 Git 暂存区，再执行 `git diff --cached --check`。脚本检查敏感文件名、PEM 身份块和常见令牌标记；仍需人工检查差异。`.gitignore` 同时排除身份文件、运行日志与本地备份目录。

产品身份仅本地独立保管：板端 `/etc/t113-mfi` 目录 0700、文件 0600。`/etc/t113-pairing`、BlueZ 配对数据库和热点配置也不进入 Git、源码归档或公开镜像。恢复公开源码及运行程序备份后，设备身份须在本地独立恢复；不要公开导出正在运行的整机文件系统。

## 专用测试固件

已制作不含产品身份的 [R5 测试镜像](docs/test-firmware-r5.md)，默认启用 HDMI 界面、功放音频、测试热点和 ADB；新增 `t113-test` 检查入口。镜像格式、组件及敏感材料排除校验通过，整机冷启动仍待重新烧录验收。

完整交付目录、离线源码恢复、版本对应关系及烧录后验收顺序见 [系统交付与恢复](docs/delivery-r5.md)。R5 镜像源配置固定在 `5bdfbf7`，后续交付文档提交不代表镜像已经重新构建。完整包同时保留实测 R2 应用恢复备份，两套程序哈希不同，不能混作同一实测固件。
