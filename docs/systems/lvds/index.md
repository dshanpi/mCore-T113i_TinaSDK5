# LVDS / M238 显示演示

这套历史系统用于 mCore-T113i 驱动 AUO M238HVN03.3 双路 LVDS 屏，提供色条、Qt 界面与本地视频开发基础。源码保留在 [feature/m238-drive-r9-lvds 分支](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/m238-drive-r9-lvds)。

它可以作为 [HMI 显示终端](../../scenarios/hmi.md) 的开发起点；仓库当前没有交付完整工业 HMI 产品，也未提供按本项目现行约定配套发布的 LVDS 镜像与差异化 SDK Release。

## 适用硬件

| 部件 | 历史适配配置 |
|---|---|
| 核心板 | [mCore-T113i](../../hardware/mcore-t113i.md) |
| 底板 | [2026-12-07 版 LVDS 底板](../../hardware/lvds-board.md) |
| 系统存储 | 512 MiB SPI NAND |
| 屏幕 | [AUO M238HVN03.3](../../hardware/m238hvn03.md) |
| 显示链路 | 双路 RGB888 LVDS，1920×1080，约 60 Hz |
| 背光 | 实屏验证使用外置背光驱动板 |

这一组合与 TEST PLUS / LT9611 的显示接口、串口、NAND 和引脚分配不同。当前 HDMI R6 镜像不能用于它。

## 版本事实

| 历史版本 | 已记录结果 | 仍未完成 |
|---|---|---|
| LVDS R6 | 原始成品从 SPI NAND 启动，实板三色条、Qt 5 Gallery 与 1080p60 H.264 视频已验证；设备树和部分构建组件做过对照 | 从历史分支完整重建并重新烧录整镜像尚未验证 |
| Dshan Drive R9 | 在 R6 基础上增加 Qt 主页和投屏试验；完成 QEMU ARM 离屏渲染、模拟接收和码流比对 | R9 实板启动、真实触摸、手机端到端投屏、硬解和扬声器未完成验收 |

这里的 **LVDS R6** 是旧底板显示版本，与 TEST PLUS 的 **HDMI R6-DEMO** 是不同系统，不能按相同的 R6 编号共用验证结论。

R9 历史界面包含 AutoKit 兼容盒的电脑转发和旧版 CarLife v1 试验入口；它不等同于后续 HDMI 分支的手机直连无线 CarPlay。ICCOA 尚未接入。

## 继续阅读

1. [接线与屏幕点亮检查](wiring.md)：确认 U15 屏线、外置背光和 DEBUG1 串口。
2. [历史源码开发](development.md)：检出固定分支版本、应用 overlay、构建和验证显示。
3. [下载与历史材料](downloads.md)：分清源码、历史镜像记录与当前可取得的材料。

完整旧版操作记录见 [Dshan Drive R9 使用说明](../../drive.md)，本系统页保留其历史范围，不将旧演示升级为已验收工业系统。
