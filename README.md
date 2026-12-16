# mCore-T113iW · D320 3.2 英寸触摸屏与 CarPlay

**[打开 D320 图文手册](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/)** · [主板实物接线图](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/wiring/) · [开机自检](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/quickstart/) · [灰屏与重连排查](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/troubleshooting/)

本分支 `feature/d320-mipi-display` 适配 **mCore-T113iW + TEST PLUS V1.1 + D320FPC2403**，目标配置为 512 MiB DRAM 和 W25N02KV 256 MiB SPI NAND。断电后，用 30 芯排线将底板 J9 接到 D320 转接板 P1，电气脚号同号对应。屏体使用模组上的 40 针 J1。[逐针定义和原理图](https://dshanpi.github.io/mCore-T113i_TinaSDK5/hardware/d320fpc2403/)

## 先按目标选入口

| 想做的事 | 从这里开始 |
|---|---|
| 已装 R4，先确认板子能用 | [检查 Qt、屏幕、触摸、无线和声卡](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/quickstart/)，这一步不需要手机 |
| 给空白板烧录 | [确认 R4 文件与 SHA-256](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/downloads/) → [LYNX 进入 FEL 并写入 NAND](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/install/) |
| 用触摸屏演示无线 CarPlay | [连接手机与排查状态](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/use/) · [车机自启配置](profiles/d320-carplay/README.md)。手机视频需要该板独立的设备身份配置 |
| 在 Tina5 上改标题、屏参或驱动 | [差异 SDK 开发](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/development/) → [编译和打包](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/build/) · [应用构建脚本说明](profiles/d320-carplay/BUILD.md) |
| 只做色条和五点触摸测试 | [R1 诊断配置](profiles/d320-test/README.md) · [原始 R1 源码](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/505a72e771a25b5f5540670ba3e1d3a1c9cd94f2) · [当时的实测记录](profiles/d320-test/VERIFICATION.md) |

## R4 本地调试版 · 2026-12-16

构建源码固定在 [`a2e811efe6c1f811a265682213094e34eb1e22fd`](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/a2e811efe6c1f811a265682213094e34eb1e22fd)。该快照的根 README 仍介绍 R1。后续说明与验证记录单独提交，R4 镜像的来源保持不变。

| 项目 | 当前配置或结果 |
|---|---|
| 显示 | LCD0，四通道 MIPI DSI，RGB888，1024 × 768。50 MHz，行总长 1076，总行数 796，约 58.38 Hz |
| 引脚 | PD0～PD9 传输 DSI。PD19 复位液晶，PB11/PWM2 控制背光。GT9xx 走 TWI2，PB10 中断，PE17 复位 |
| 实板已检查 | 整机烧录、首次启动和软件重启、Qt、24 格交替色块、运动图、本地 H.264 硬件视频层。GT9xx 已枚举 |
| 仍需复验 | 手指操作、真实 iPhone 视频和重连、音频听感、独立断电冷启动、长时间运行。启动初期还观察到 USB Hub 重枚举 |

旧 R1 和 R2a 使用 24 MHz。R2a 已有手机视频和触摸操作记录，仍报告竖纹。R3 升至 50 MHz 后灰屏。R4 扩大水平消隐，同一面板恢复完整画面。参见 [时序对照](profiles/d320-carplay/TIMING-AUDIT.md) 与 [分版本验证](profiles/d320-carplay/VERIFICATION.md)。

## 开发文件

- [设备树](overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts) 和 [内核配置](overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/config-5.4)
- [D320 驱动](overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/lcd/d320fpc2403.c) 和 [独立触摸测试程序](profiles/d320-test/d320-fb-test.c)
- [Qt 首页](overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/cockpit/drive.cpp) 和 [无线接收程序](overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/wireless/receiver.cpp)
- [Tina5 基础 SDK](https://forums.100ask.net/t/topic/7393) 和 [固定组件清单](meta/source-manifest.xml)

**R4 暂无公开镜像和配套差异 SDK 下载。** 复现整机需要匹配的 Buildroot 工具链、媒体库、R6 打包基线及单独取得的干净 rootfs 种子。当前尚未用新下载的基础包独立走完整套构建。产品证书、私钥和手机配对数据库由设备方单独保管。

J9 改接 LT9611 时请切换到 [HDMI 分支](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/1080p-hdmi-display)，[HDMI 历史说明](README-HDMI-HISTORY.md)保留供参考。旧版底板与 M238 屏请查阅 [LVDS 分支](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/m238-drive-r9-lvds)。
