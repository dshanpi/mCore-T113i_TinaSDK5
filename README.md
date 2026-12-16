# mCore-T113iW 硬件资料与系统手册

按显示硬件选择教程。TEST PLUS V1.1 的 J9 可以接 D320 或 LT9611，两套固件的屏参和控制脚用途不同。

| 硬件与场景 | 文档 |
|---|---|
| 3.2 英寸 D320 MIPI 触摸屏 | [R4 图文手册](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/) · [逐针接线](docs/hardware/d320fpc2403.md) · [源码分支](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/d320-mipi-display)。本地调试版，暂无公开成套下载 |
| LT9611 HDMI 1080p | [HDMI R6 手册](docs/systems/hdmi-carplay/index.md) · [成套下载](docs/systems/hdmi-carplay/downloads.md) |
| M238 LVDS 或墨水屏 | [按应用场景选择](docs/scenarios/index.md) · [全部系统手册](docs/systems/index.md) |

下面保留 LT9611 HDMI 工程说明，其中 R2、R4、R6 等编号仅指 HDMI 系统。

## TEST PLUS V1.1 · LT9611 HDMI 1080p

**[使用文档站](https://dshanpi.github.io/mCore-T113i_TinaSDK5/) · [硬件规格](docs/HARDWARE.md) · [接口引脚](docs/INTERFACES.md) · [安装使用](docs/INSTALL.md) · [镜像与 SDK 下载](docs/CATALOG.md) · [差异化 SDK 开发](docs/DEVELOPMENT.md)**

文档站沿用 EinkOS 的 Astro + Starlight。每个系统版本的镜像与对应差异化 SDK 放在同一个 GitHub Release；R6 对应 [hdmi-r6-demo-20261214](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/hdmi-r6-demo-20261214)，构建源码固定为 `9cb64b6c3a19fd1b0ec16626176d36d385e70db5`。当前文档更新不会改变该镜像内容。发布方式见 [发布约定](docs/PLATFORM.md)，网站维护见 [SITE](docs/SITE.md)。

HDMI 工程基于 `feature/1080p-hdmi-display`，适用于 512 MiB DRAM、**W25N02KV 256 MiB SPI NAND** 和 HDMI_LT9611_V10；文档发布分支为 `docs/platform-catalog`。R4 的根分区比 R2 大，重新烧录前备份 UDISK。请勿刷到 128 MiB 设备。旧版 AUO 双路 LVDS 工程保留在 [feature/m238-drive-r9-lvds](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/m238-drive-r9-lvds)。

截至 **2026-12-14**，R2 基础系统加增量应用已验证真实 iPhone 无线 CarPlay 的发现、配对、认证、自动加入 5 GHz 热点、1080p HDMI 画面、模拟触摸，以及底板功放音乐播放。[R6-DEMO 开机演示镜像](docs/demo-r6.md) 已重刷成功，并通过首次启动、本地身份恢复后的软件重启和无线/Qt 自启检查；本轮真实手机画面与音频仍待现场验收。**旧 R4 镜像不含本轮 CarPlay 修复**。本仓库备份差异源码，不包含产品证书、私钥或手机配对信息。

## 实板验证

下表记录 R2 加增量应用的历史实测，不代表 R6 已完成相同验收。R6 已重刷并验证 W25N02KV 256 MiB、1004 个正常 PEB/0 坏块、5 GHz 热点与 Qt 自动启动、默认 ADB 关闭；LT9611 读回输入 1920×1080、HPD 高和 PLL 锁定。首轮候选还验证了发现窗口重开。完整证据与未完成项见 [R6 验证记录](docs/demo-r6.md#验证记录)。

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
| USB | USB0 Device、USB1 Host | USB3 下载口用于 FEL；R6 维护 ADB 尚有断连问题，见下文。Host 可接键鼠 |

## 构建

使用与差异包 `meta/source-manifest.xml` 组件提交清单匹配的 Tina SDK 工作副本；历史目录名或“5.1 v1.2”简称不能替代准确基线检查。基础 SDK 从 [Tina5 T113 SDK 资料页](https://forums.100ask.net/t/topic/7393) 取得，使用其中基础源码并核验组件；页面的 T113s3-Pro 扩展补丁不是本项目 TEST PLUS 目标，不要叠加。以下脚本会覆盖同路径文件，校验 SHA256 及符号链接。历史补丁集 `patches/series` 仅用于重放旧 LVDS 基线。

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

目标板名为 `dshanpi_mcorew`，Buildroot 配置为 `sun8iw20p1_testplus_hdmi_defconfig`。R4/R5/R6 使用 380 LEB 根分区，mkfs.ubifs 上限 375。构建基于现有 SDK 工具链、干净 rootfs 和固定版本接收端输出，尚未验证全新 SDK 从零全量编译。R6 独立镜像的专用构建步骤、精确源码版本和校验值见 [R6 构建记录](docs/demo-r6.md#构建)。历史 R4 镜像 SHA256 为 `2bbf830b3ea6efeb311948cc5774d5f3f457f66bf00348cb6ad954492d70373c`，不能代替 R6 演示镜像。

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

Qt 本地界面无触摸时使用鼠标或键盘左右键、回车、Esc；这些输入不等于已经映射到手机 CarPlay 画布。普通 overlay 的无线测试热点需手动开启。**R6-DEMO** 自动开启热点和 CarPlay 页面，默认关闭 ADB；串口维护可用。`m238-adb` 可尝试开启维护服务，但当前存在内核 USB suspend 后断连的问题，尚未修复验收，不应依赖它完成维护。历史 **R5-TEST** 配置会自动开启测试热点和 ADB，配置差异见下方专用固件说明。

## 无线 CarPlay 使用

1. 确认当前板已在本地独立配置设备身份，再启动底板、HDMI 和喇叭。公开镜像不含设备身份；未初始化的新板不能完成真实 CarPlay 认证。模拟音频由 `S47testplus-audio` 配置，Qt 由 `S99m238lvds` 启动。
2. R6-DEMO 会自动准备无线接口并启动热点；普通 overlay 或历史 R2 增量系统需执行一次 `t113-hotspot start`。热点使用随机口令，只提供本地网络。手机连接通过 CarPlay 的蓝牙交接完成，无需扫码或 USB 投屏。
3. R6-DEMO 自动进入 CarPlay 发现页面；手动进入或重新开启发现可执行 `m238-control carplay`。在 iPhone「设置 → 通用 → CarPlay 车载」选择 `T113i-Drive`，核对 HDMI 与手机显示的六位码，在板端执行 `m238-control ok` 并在手机确认。发现窗口 5 分钟，配对确认窗口 120 秒。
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

`TARGET_DIR` 必须是 SDK 的暂存 rootfs；安装完成后仍需执行 SDK 的 rootfs 生成及打包步骤。R6-DEMO 使用此安装流程制作独立整机镜像，最终候选已重刷启动，本地独立恢复身份及配对数据后再次软件重启通过；真实手机画面与音频仍待验收，不沿用 R2 的结果作为结论。当前未完成独立断电冷启动验证。

## 备份与文档

- [本轮版本与验证记录](meta/carplay-20261214.md)：硬件、修复、实测证据、程序哈希和未完成项。
- [R6 开机演示镜像](docs/demo-r6.md)：启动流程、精确版本、镜像校验、当前验收状态和维护限制。
- [无线连接、音频和排障](docs/wireless.md)：配对状态、AAC 缓冲、模拟触摸及依赖。
- [覆盖范围](meta/scope.md)：本分支与旧 LVDS 文档的边界。
- `meta/overlay.sha256`、`overlay-files.tsv`、`overlay-symlinks.tsv`：覆盖文件、权限和校验清单。

提交前执行 `python3 scripts/audit_public.py` 审核 Git 暂存区，再执行 `git diff --cached --check`。脚本检查敏感文件名、PEM 身份块和常见令牌标记；仍需人工检查差异。`.gitignore` 同时排除身份文件、运行日志与本地备份目录。

产品身份仅本地独立保管：板端 `/etc/t113-mfi` 目录 0700、文件 0600。`/etc/t113-pairing`、BlueZ 配对数据库和热点配置也不进入 Git、源码归档或公开镜像。恢复公开源码及运行程序备份后，设备身份须在本地独立恢复；不要公开导出正在运行的整机文件系统。当前优先完成演示，强保护另做：此镜像不提供硬件绑定，也不保证 Linux 用户态私钥不可提取。

## 专用演示与测试固件

[R6-DEMO](docs/demo-r6.md) 是当前开机 CarPlay 演示候选，默认启动 HDMI 界面、功放音频、5 GHz 热点和蓝牙发现，默认关闭 ADB。镜像不含设备身份，须在当前板本地独立恢复。已完成重刷、首次启动和恢复身份后的软件重启；真实手机画面与音频仍待现场验收。源码版本为 `9cb64b6`，后续文档更新不改变镜像来源。

历史 [R5 测试镜像](docs/test-firmware-r5.md) 默认启用 HDMI 界面、功放音频、测试热点和 ADB，提供 `t113-test` 检查入口。R5 完成格式、组件及敏感材料排除校验，但未烧录验收；不要把 R6 的烧录结果记到 R5。

完整交付目录、离线源码恢复、版本对应关系及烧录后验收顺序见 [系统交付与恢复](docs/delivery-r5.md)。R5 镜像源配置固定在 `5bdfbf7`，后续交付文档提交不代表镜像已经重新构建。完整包同时保留实测 R2 应用恢复备份，两套程序哈希不同，不能混作同一实测固件。
