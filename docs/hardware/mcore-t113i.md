# mCore-T113i 核心板

mCore-T113i 是本项目使用的核心板，底板负责提供显示、下载、调试和外设连接。选择系统时，需要同时核对核心板上的存储配置和配套底板，不能只看“T113i”这个名称。

## 核心板实物

<div class="hardware-photo">

[![mCoreW-T113i V1.0 核心板正面实物，可见 T113-i 主芯片、存储芯片和无线模块](../public/images/mcore-t113iw-core-board.png)](../public/images/mcore-t113iw-core-board.png)

</div>

图为本项目提供的核心板原图，板上丝印为 **mCoreW-T113i V1.0**。左上是 T113-i 主芯片，右下带屏蔽罩的区域是无线模块，板边为底板连接焊盘。点击图片可查看原始大图。

## 已记录的配置

下表描述当前 TEST PLUS HDMI 演示组合中的核心板配置，不代表所有 mCore-T113i 产品批次。

| 项目 | 记录值 |
|---|---|
| 核心板 | DshanPI mCore-T113i |
| 处理器 | 全志 T113i |
| 内存 | 512 MiB DRAM |
| 系统存储 | Winbond W25N02KV，256 MiB SPI NAND |
| NAND 实读 ID | `EF AA 22` |
| NAND 控制器 | SPI0；当前 HDMI 系统采用 24 MHz 单线读写 |
| 系统基础 | Tina SDK、Linux 5.4、Buildroot；具体版本由每个系统的源码清单确定 |

当前资料没有核验核心板尺寸、供电额定范围、CPU 工作频率或各产品批次的完整规格。购买、设计新底板时，应取得对应修订的原始规格与原理图。

## 核心板与底板之间的接口

以下是本项目已经使用或配置的信号组。SoC 引脚名称不是连接器脚号；实际连接位置请按配套底板页面查看。

| 信号组 | 当前记录 | 接线资料 |
|---|---|---|
| SPI0 NAND | PC2 CLK、PC3 CS、PC4 IO0、PC5 IO1、PC6 IO2、PC7 IO3 | 板载存储信号，不作为普通 SPI 扩展口接线 |
| 显示 | HDMI 组合使用 PD0～PD9 的 MIPI DSI；旧屏幕组合使用 PD0～PD19 的双路 LVDS | [LT9611 模块](lt9611.md) · [旧 LVDS 底板](lvds-board.md) |
| 调试串口 | TEST PLUS 使用 UART0，旧底板 DEBUG1 使用 UART3 | [TEST PLUS 接口](test-plus-v11.md) · [旧底板接口](lvds-board.md) |
| 网络与外设 | SDIO、蓝牙 UART、以太网、USB、TF、SPI1、模拟音频 | [TEST PLUS V1.1](test-plus-v11.md)；是否可用取决于底板和系统配置 |

显示信号存在复用：旧 LVDS 使用 PD10～PD19，因此禁用 SPI1；当前 HDMI 组合中的 PD10～PD13 可配置为 SPI1。PD22 在旧底板上用于背光，当前 HDMI 系统不启用该 PWM，不能把旧背光接法用于其他底板。

## 对应系统

| 配套硬件 | 入口 | 存储边界 |
|---|---|---|
| TEST PLUS V1.1＋HDMI_LT9611_V10 | [HDMI / CarPlay 系统](../systems/hdmi-carplay/index.md) | 当前 R6 镜像针对 W25N02KV 256 MiB NAND；不能刷到 128 MiB NAND |
| 2026-12-07 旧底板＋M238HVN03.3 | [历史 LVDS 系统](../systems/lvds/index.md) | 历史目标为 512 MiB SPI NAND；不可与当前 HDMI 镜像互换 |

硬件具备接口不等于该镜像已经完成外设验收。请在对应系统页查看实测状态、下载版本和开发方式。

应用场景：[CarPlay 车载娱乐](../scenarios/carplay.md)、[工业 HMI 的 LVDS 显示基础](../scenarios/hmi.md)。按场景页列出的底板和系统继续阅读。

资料依据：[原硬件记录（固定提交）](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/6816349b0a69adc2f2e78a38390aa7e1c594f41a/docs/HARDWARE.md)、[接口记录（固定提交）](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/6816349b0a69adc2f2e78a38390aa7e1c594f41a/docs/INTERFACES.md)、[历史 LVDS 使用说明](../drive.md)。
