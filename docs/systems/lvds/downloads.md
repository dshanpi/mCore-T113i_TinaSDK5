# LVDS 源码与历史材料

当前可取得的是 **M238 双路 LVDS 历史源码、覆盖清单和开发记录**。本项目尚未提供按现行交付约定成套发布的 LVDS 镜像与差异化 SDK Release，也未发布完整工业 HMI 成品。

**只有硬件、准备首次安装：** 本页能提供源码，不能提供可直接烧录的镜像。按下面的固定版本取得源码后，可继续核对基础 SDK 和研究显示适配；完整重建与烧录仍需自行验证。

**已有匹配旧系统：** 可直接进入 [接线与板端显示检查](wiring.md)，无需为了检查色条重新下载或烧录。已持有历史镜像时，先看本页的 [来源与版本要求](#历史镜像记录代表什么)。

## 可以取得的内容

| 材料 | 入口与用途 |
|---|---|
| 历史开发分支 | [feature/m238-drive-r9-lvds](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/m238-drive-r9-lvds)，查看旧底板显示与 Qt 源码 |
| 本教程固定版本 | [61dee1a](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/61dee1afa1e2ab243f36af56444d52bdc6788274)，用于对照教程及重新开发 |
| 基础 SDK 获取入口 | [Tina5 T113 SDK 资料页](https://forums.100ask.net/t/topic/7393)，取得基础源码后仍需按组件清单核验 |
| 历史 R9 使用说明 | [Dshan Drive R9](../../drive.md)，保留旧界面与试验流程 |
| 历史构建与验证 | [build-validation.md](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/61dee1afa1e2ab243f36af56444d52bdc6788274/meta/build-validation.md) |

源码可用 Git 获取，具体操作见 [LVDS 开发教程](development.md)。GitHub 的分支 ZIP 是源码归档，不是可直接烧录的 `.img`，也不构成某个公开镜像的配套 Release。

## 历史镜像记录代表什么

旧文档记录了 LVDS R6 原始成品和 `T113i-M238-Drive-R9-NAND512.img`。其中 LVDS R6 有显示、Qt 和本地视频实板记录；R9 从旧 R6 镜像重新封装，尚未完成该版实板启动和手机端到端验收。

文档中的镜像名称、哈希和历史烧录步骤用于追溯，不能代替当前可下载且经核对的 Release 附件。因此本页不把它们作为现成镜像下载入口。若已持有历史镜像，先核对来源、版本和 **2026-12-07 版底板＋512 MiB NAND＋M238HVN03.3** 目标，再按其原始记录操作。

TEST PLUS 的 HDMI R6-DEMO 对应 256 MiB NAND、LT9611、UART0 和另一套引脚配置，不能用于补充这里缺少的 LVDS 镜像。

取得源码后的下一步：[在 Linux 主机上固定版本并开发](development.md)。已有系统的下一步：[核对接线并检查显示](wiring.md)。返回 [LVDS 系统概览](index.md)。
