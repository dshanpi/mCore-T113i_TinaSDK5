# 墨水屏信息看板

如果你的目标是日历、阅读或设备状态看板，可以从独立项目 **EinkOS** 的支持硬件与应用教程开始。现有日历、阅读和连接功能见 [官方用户指南](https://dshanpi.github.io/EinkOS/user-guide/)；具体看板内容按应用需求继续开发。

## 先确认支持硬件

[EinkOS v0.1.0 预发布](https://github.com/dshanpi/EinkOS/releases/tag/v0.1.0) 的现有安装目标为 **`100ask_t113s3-pro`＋3.52 英寸 240×360 单色 EPD＋`evb1_auto_nand` NAND 配置**。先按 [官方硬件说明](https://dshanpi.github.io/EinkOS/hardware/) 核对板卡、屏幕和转接板；本地 [EinkOS 系统页](../systems/einkos/index.md) 汇总这一路线的版本与入口。

当前仓库没有交付 TEST PLUS V1.1 的墨水屏适配镜像。HDMI 和 LVDS 镜像不适用于墨水屏，不能只更换屏幕就直接使用。

## 已有支持硬件时

1. 从 [v0.1.0 Release](https://github.com/dshanpi/EinkOS/releases/tag/v0.1.0) 下载镜像、校验文件和版本／验证记录。该版本仍是预发布，不能当作稳定版验收结论。
2. 按 [安装指南](https://dshanpi.github.io/EinkOS/install/) 校验、解压 `.img.gz`，再用 LYNX 烧录得到的 `.img`。
3. 按 [首次使用流程](https://dshanpi.github.io/EinkOS/quickstart/) 检查桌面和按键，再使用日历、阅读与连接功能。
4. 二次开发进入 [构建教程](https://dshanpi.github.io/EinkOS/build/)，并按 [系统源码说明](https://dshanpi.github.io/EinkOS/sources/) 核对镜像对应版本。

这条安装路线面向上述外部硬件；使用其他板型时先确认原项目的支持范围。

## 想移植到新的 mCore-T113i 组合时

只有 mCore-T113i／TEST PLUS 时，下一步是 [EinkOS 板级移植说明](https://dshanpi.github.io/EinkOS/board-porting/)。先确定屏幕的控制器、接口、供电和刷新要求，再评估驱动、波形文件、引脚冲突和应用适配。当前没有可直接烧录到该组合的 EinkOS 镜像。

完成移植后，应为该硬件组合建立独立系统手册与版本下载，并记录实板验收。返回 [EinkOS 系统入口](../systems/einkos/index.md) 可查看现有外部版本及对应教程。
