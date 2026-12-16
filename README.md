# mCore-T113i · D320FPC2403 3.2 寸 MIPI DSI 测试固件

本分支 `feature/d320-mipi-display` 维护 D320FPC2403 的原生 DSI 显示与 GT9xx 触摸适配。候选硬件为 **mCore-T113i、512 MiB 内存、W25N02KV 256 MiB SPI NAND、TEST PLUS V1.1 的 J9**，不经过 LT9611。

**当前状态（2026-12-16）：R1 已烧录启动，用户确认完整测试界面、五点靶标全部变绿、拖动轨迹跟手；软件重启后显示、触摸及测试程序自动启动。** 本版仍为调试固件：DSI `trans_fast` 错误计数持续增长，独立断电冷启动和长期稳定性尚未验收。详见[逐项实测记录](profiles/d320-test/VERIFICATION.md)。

## 从这里开始

- [接线、屏参、开机测试和串口排查](profiles/d320-test/README.md)：按实物 J9 脚号核对，不能只看 SoC GPIO 名称。
- [独立构建说明](profiles/d320-test/BUILD.md)：基础 SDK、固定源码、干净 rootfs 种子与保留引导组件的打包流程。
- [设备树](overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts)、[屏驱动](overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/lcd/d320fpc2403.c)、[测试界面](profiles/d320-test/d320-fb-test.c)。
- [基础 Tina5 SDK 下载](https://forums.100ask.net/t/topic/7393)；[固定组件提交](meta/source-manifest.xml)。

## 本轮改动

- 从用户 A133 SDK 的 `b6/linux-4.9/board.dts` 和 `d320fpc2403` 移植初始化。32 条 DCS 命令的顺序与载荷保持一致，修正参考延时表的计数字段。
- 屏参为 1024×768、4 lane、RGB888、24 MHz，按总周期计算约 **28.715 Hz**；本版没有声称达到 60 Hz。
- 显示复位用 PD19，背光用 PB11/PWM2；触摸用 TWI2、PB10 中断、PE17 复位。与旧 HDMI 的 PE17 桥片复位分工不同。
- 恢复 T113 原厂早期 BSP 的低速 Combo PHY PLL 分频，使该屏的 144 Mbit/s lane rate 有可表达的分频参数；实际时钟仍须上板读回和测量。
- 开机启动色条、棋盘和触摸轨迹界面，关闭该测试不需要的 HDMI、CarPlay、无线和媒体自启。

## 与旧系统的边界

本分支继承已验证的 R6 NAND 引导、UART0 和分区容器；内核、DTB 与专用 rootfs 已替换。旧 HDMI/CarPlay 的实测结果不代表新 DSI 固件通过。仓库中的历史应用与驱动保留作来源，不是本镜像的功能承诺。

HDMI 历史说明在 [README-HDMI-HISTORY.md](README-HDMI-HISTORY.md)；继续使用原系统应切回 [feature/1080p-hdmi-display](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/1080p-hdmi-display)。旧 LVDS 工程在 [feature/m238-drive-r9-lvds](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/m238-drive-r9-lvds)。

镜像和差异源码不包含产品证书、私钥、手机配对数据库或工位访问凭据。公开发布需在同一个版本 Release 配套放置镜像、差异 SDK 与验证记录；本地候选打包完成不等于已公开发布。
