# mCore-T113i · M238HVN03.3 双路 LVDS

当前分支 `feature/m238-drive-r9-lvds` 保留旧底板的 R9 源码和 SDK 覆盖清单。换板前请先阅读 [LT9611 HDMI 迁移说明](docs/lt9611-handoff.md)。新板的 LT9611 驱动和引脚尚未适配。

| 使用目的 | 入口 |
| --- | --- |
| 直接编译当前 LVDS 版本 | 下方「应用 overlay 与编译」，无需重复打补丁 |
| 查看从 Qt5 基线到 R6、R8、R9 的变化 | [四段补丁及应用顺序](patches/README.md) |
| 单独测试 1080p60 | [可选补丁 0005](patches/optional/0005-projection-1080p60.patch)，默认不启用 |
| 检查补丁能否复现对应 Git 树 | 在仓库根目录运行 `./scripts/verify_patches.sh` |

适用于 2026-12-07 版底板、512 MiB SPI NAND 和 AUO M238HVN03.3。屏接口为 1920×1080、双路 RGB888 LVDS。R6 实板已显示开机三色条、Qt 5 Gallery，并播放了 1080p60 H.264 视频。实物排线使用**上接触面**。核对脚号时先认连接器的 1 脚标记，再用通断档确认，尤其注意排线翻面后的方向。

## Dshan Drive R9

投屏默认请求 1080p30，可在「系统信息」中切换至 720p30。两档均已通过 ARM 模拟接收及 FFmpeg 逐帧比对。

[R9 烧录和车机界面](docs/drive.md) 介绍开机自启、无触摸操作和视频测试。R9 使用全屏 Qt 首页，支持 AutoKit 兼容接收盒主机端和旧版 CarLife v1 局域网客户端。ICCOA 尚未接入。已完成 QEMU ARM 离屏渲染，尚待实板和手机测试。另见 [R6 临时部署](docs/projection.md) 和 [车机背景](docs/drive-wallpaper.md)。

## LVDS 引脚对照

每路有四对数据和一对时钟。下表中每个单元格都按 **正端 / 负端** 排列。J3 为底板上的核心板焊盘，U15 为底板屏座，屏端采用实测可用排线的反序映射。PCB 丝印和网络名保留了部分 DSI 别名，功能列给出 Linux 实际选择的 LVDS 信号。

| Linux 功能 | T113-i 正 / 负 | J3 正 / 负 | U15 正 / 负 | 屏端正 / 负 | PCB 网络正 / 负 |
|---|---|---|---|---|---|
| LVDS0 数据 0 | PD0 / PD1 | 38 / 37 | 29 / 30 | 2 / 1 | DSI_D0P / DSI_D0N |
| LVDS0 数据 1 | PD2 / PD3 | 40 / 39 | 27 / 28 | 4 / 3 | DSI_D1P / DSI_D1N |
| LVDS0 数据 2 | PD4 / PD5 | 42 / 41 | 25 / 26 | 6 / 5 | DSI_CKP / DSI_CKN |
| LVDS0 时钟 | PD6 / PD7 | 44 / 43 | 22 / 23 | 9 / 8 | DSI_D2P / DSI_D2N |
| LVDS0 数据 3 | PD8 / PD9 | 46 / 45 | 20 / 21 | 11 / 10 | DSI_D3P / DSI_D3N |
| LVDS1 数据 0 | PD10 / PD11 | 25 / 26 | 18 / 19 | 13 / 12 | LVDS1_V0P / LVDS1_V0N |
| LVDS1 数据 1 | PD12 / PD13 | 27 / 28 | 15 / 16 | 16 / 15 | LVDS1_V1P / LVDS1_V1N |
| LVDS1 数据 2 | PD14 / PD15 | 29 / 33 | 12 / 13 | 19 / 18 | LVDS1_V2P / LVDS1_V2N |
| LVDS1 时钟 | PD16 / PD17 | 32 / 31 | 10 / 11 | 21 / 20 | LVDS1_CKP / LVDS1_CKN |
| LVDS1 数据 3 | PD18 / PD19 | 30 / 35 | 8 / 9 | 23 / 22 | LVDS1_V3P / LVDS1_V3N |

两组引脚在 active 状态均选 **MUX 3**，PD0～PD9 选择 `lvds0`，PD10～PD19 选择 `lvds1`，驱动能力 10 mA，偏置关闭。sleep 状态下二十根线均选 `io_disabled`。SPI1 已禁用以释放第二路 LVDS 使用的引脚。U15 的 1、2、3 脚经 L1 接屏逻辑电源 5 V，对应屏端 30、29、28 脚。U15 的 14、17、24 脚接地。

## 背光、串口及其余引脚

以下覆盖 R6 实板 Linux pinctrl 在 NAND 启动后报告的所有已占用 PIO。外设驱动能随休眠、插卡和电源状态切换复用。无线相关条目表示引脚分配，射频功能须另行验收。

| 用途 | SoC 引脚及方向或信号 | 复用及板上用途 |
|---|---|---|
| 背光 | PD22 → J3.34 | MUX 5，PWM7，1 kHz，正常极性。板载路径经 R75、R58 到 OB3350 第 8 脚。R6 的最终 `lcd_backlight=0`，实屏验证使用外置背光驱动。该硬件已确认 PD22 专用于背光，CPU 调压不占用 PWM7 |
| DEBUG1 | PB6 TX → 2 脚；PB7 RX ← 3 脚；4 脚 GND | MUX 7，UART3，Linux `ttyS3`，115200 8N1。USB 串口模块 RX 接 2，TX 接 3，GND 接 4，模块电源脚留空 |
| UART0 | PB8 TX、PB9 RX | MUX 6，`uart0` |
| UART2 | PB0 TX、PB1 RX | MUX 7，`uart2` |
| SPI NAND | PC2 CLK、PC3 CS0、PC4 MOSI/IO0、PC5 MISO/IO1、PC6 WP/IO2、PC7 HOLD/IO3 | MUX 2，`spi0`，512 MiB NAND。共用 PC 引脚的 SDC2 已禁用 |
| TF 卡 | PF0 D1、PF1 D0、PF2 CLK、PF3 CMD、PF4 D3、PF5 D2；PF6 卡检测 | 工作时 MUX 2，`sdc0`。本次采样时 PF0～PF5 为 `gpio_in`，PF6 为低有效检测输入 |
| SDIO | PG0 CLK、PG1 CMD、PG2 D0、PG3 D1、PG4 D2、PG5 D3 | MUX 2，`sdc1` |
| 无线串口 | PG6 TX、PG7 RX、PG8 RTS、PG9 CTS | MUX 2，`uart1` |
| 无线时钟 | PG11 | MUX 5，`clk_fanout1` |
| WLAN GPIO | PB12 输出、PG10 输入 | `wlan_regon`、`wlan_hostwake` |
| 蓝牙 GPIO | PG16 输出、PG17 输入、PG18 输出 | `bt_wake`、`bt_hostwake`、`bt_rst`，DTS 中复位低有效 |

其余由该 PIO 控制器列出的脚在本次采样中均为 `UNCLAIMED`，包括 PB2～PB5、PB10～PB11、PC0～PC1、PD20～PD21、PE0～PE17、PG12～PG15。GMAC、CSI 和电阻触摸控制器在本板 DTS 中已禁用。

## 屏参与启动顺序

| 配置项 | R6 设置 |
|---|---|
| 面板驱动 / 接口 | `m238hvn03`，`lcd_if=3`，`lcd_lvds_if=1` |
| 数据映射 | `lcd_lvds_mode=0`，NS/VESA；`lcd_lvds_colordepth=0`，8 位/色；`lcd_frm=0` |
| 像素时钟 | `lcd_dclk_freq=146` MHz，全像素域；每路时钟标称约 73 MHz |
| 水平时序 | 有效 1920，总长 2100，`hspw=40`，`hbp=120`（含同步宽度），前肩 60 |
| 垂直时序 | 有效 1080，总长 1160，`vspw=5`，`vbp=40`（含同步宽度），前肩 40 |
| 标称刷新率 | 146 MHz ÷ 2100 ÷ 1160 ≈ 59.93 Hz |

U-Boot 关闭 DISP，Linux 面板驱动启用供电和引脚后等待 10 ms，启用 TCON 后等待 500 ms，再执行背光使能。R9 启动脚本在 fb0 启动车机界面。LCD 最终亮度以 DTS 末尾的覆盖值为准。

## 应用 overlay 与编译

在 Linux 上检出本分支，使用仓库原有覆盖脚本应用到一份原厂衍生的 `T113-tina5v1.2-sdk` 工作副本。SDK 需要有 `.repo` 和 `build.sh`。覆盖脚本会替换同路径文件，并校验文件哈希和符号链接。

```sh
git clone --branch feature/m238-drive-r9-lvds https://github.com/dshanpi/mCore-T113i_TinaSDK5.git
cd mCore-T113i_TinaSDK5
./scripts/apply_overlay.sh /path/to/T113-tina5v1.2-sdk
cd /path/to/T113-tina5v1.2-sdk
./build.sh autoconfig -o buildroot -i t113_i -b dshanpi_mcorew -n default -k linux-5.4
./build.sh bootloader
./build.sh
./build.sh pack
```

目标板名沿用 `dshanpi_mcorew`。打包产物通常为 `out/t113_i_linux_dshanpi_mcorew_uart0.img`；文件名中的 `uart0` 是打包命名，DEBUG1 的实物控制台为 UART3。原 R6 成品镜像 SHA256 为 `ed1474ae0b142a928d01c73b96be3ad7e7340110d70a11fc48a7466fa01a3964`。本分支按 SDK 原生构建目录组织，可在修改后重新编译；Git 中保存源码和覆盖清单。原 R6 的开机、Qt 和视频验证记录见 [验证说明](meta/build-validation.md)。

## 实板复核

```sh
cat /proc/cmdline
tr -d '\0' </proc/device-tree/chosen/firmware-id; echo
grep -qs ' /sys/kernel/debug debugfs ' /proc/mounts || mount -t debugfs none /sys/kernel/debug
cat /sys/kernel/debug/pinctrl/pio/pinmux-pins
cat /sys/kernel/debug/gpio
cat /sys/kernel/debug/pwm
cat /sys/class/disp/disp/attr/sys
/etc/init.d/S99m238lvds stop
m238-lvds-test normal
QT_QPA_PLATFORM=linuxfb QT_QUICK_BACKEND=software qt5-quickcontrols2-gallery
```

退出 Qt 后可用 `tplayerdemo /path/to/video.mp4` 播放本地视频。设备树、驱动和 rootfs 启动入口可从下列文件追踪。

- [板级设备树](overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts)
- [启动串口配置](overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/sys_config.fex)
- [Linux 面板驱动](overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/lcd/m238hvn03.c)
- [车机启动脚本](overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/rootfs-overlay/etc/init.d/S99m238lvds)
