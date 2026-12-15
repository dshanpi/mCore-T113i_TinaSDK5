# EinkOS / 墨水屏系统

EinkOS 是独立的墨水屏项目。本页连接到它的硬件、安装和下载教程；**本仓库尚未交付 mCore-T113i／TEST PLUS 的 EinkOS 移植**。

## 已有下载对应哪套硬件

原项目 [v0.1.0 预发布](https://github.com/dshanpi/EinkOS/releases/tag/v0.1.0) 的安装目标如下，详细接线以 [EinkOS 硬件说明](https://dshanpi.github.io/EinkOS/hardware/) 为准：

| 项目 | 对应目标 |
|---|---|
| 主板 | `100ask_t113s3-pro` |
| 屏幕 | 3.52 英寸、240×360 单色 EPD，配套转接板 |
| 存储配置 | `evb1_auto_nand` NAND |
| 历史镜像文件 | `EinkOS-v0.1.0-100ask-t113-pro-240x360.img.gz` |
| 发布状态 | 预发布，实机验收及系统来源审核仍有缺项，按原项目版本说明判断 |

文件名沿用 `100ask-t113-pro-240x360` 标识，板型以原项目的安装说明和版本锁为准。相同 T113 名称不能作为 mCore／TEST PLUS 镜像兼容的依据。

## 已有上述硬件：安装与使用

1. [核对板型、屏幕和接线](https://dshanpi.github.io/EinkOS/hardware/)。
2. 在 [v0.1.0 Release](https://github.com/dshanpi/EinkOS/releases/tag/v0.1.0) 取得镜像、`SHA256SUMS`、`release-lock.json` 和 `validation.json`，阅读该版本未验证项。
3. 按 [安装指南](https://dshanpi.github.io/EinkOS/install/) 备份、校验并解压 `.img.gz`，使用 LYNX 烧录解压后的 `.img`。
4. 按 [首次使用流程](https://dshanpi.github.io/EinkOS/quickstart/) 检查桌面、按键与应用；后续操作见 [用户指南](https://dshanpi.github.io/EinkOS/user-guide/)。

需要修改时，继续原项目的 [构建教程](https://dshanpi.github.io/EinkOS/build/) 和 [系统源码说明](https://dshanpi.github.io/EinkOS/sources/)，核对所用镜像的应用与硬件源码版本。

## 本仓库当前板型的状态

如果手头只有 mCore-T113i／TEST PLUS，当前能做的是评估移植；没有该组合的墨水屏接线教程、可烧录镜像或配套 SDK Release。EinkOS 的上述外部版本不能刷入 TEST PLUS 或旧 LVDS 底板。

移植的下一步是阅读 [EinkOS 板级移植说明](https://dshanpi.github.io/EinkOS/board-porting/)，按屏幕控制器、供电、引脚和刷新要求评估差距。选用现成支持硬件时，从上面的硬件说明开始。返回 [墨水屏场景](../../scenarios/eink.md) 或 [系统目录](../index.md)。
