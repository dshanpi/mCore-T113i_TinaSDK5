# 原理图与硬件资料下载

核心板、底板的原始硬件资料统一存放在 [百问网 mCore-T113iW 资源目录](https://dl.100ask.net/Hardware/MPU/mCore-T113iW/)。目录位置是 **Hardware → MPU → mCore-T113iW**；目前有下面 3 个文件。

## 核心板资料

| 文件 | 用途 | 查看与下载 |
|---|---|---|
| `DshanPI-mCore-T113iW_SCH_V1.pdf` | 核心板器件、供电、存储、无线及 J1 140P 引出定义 | [官方原件](https://dl.100ask.net/Hardware/MPU/mCore-T113iW/DshanPI-mCore-T113iW_SCH_V1.pdf) · [本站副本](../public/hardware/mcore-t113iw-core-v1.pdf) |
| `DshanPI-mCore-T113iW核心板引脚表_含复用功能.xlsx` | 对外焊盘、GPIO 与 Function 复用；另含板内未引出 GPIO | [在线交互查询](mcore-t113i/pinout.md) · [本站 XLSX](../public/hardware/mcore-t113iw-pinout.xlsx) · [官方原件](https://dl.100ask.net/Hardware/MPU/mCore-T113iW/DshanPI-mCore-T113iW%E6%A0%B8%E5%BF%83%E6%9D%BF%E5%BC%95%E8%84%9A%E8%A1%A8_%E5%90%AB%E5%A4%8D%E7%94%A8%E5%8A%9F%E8%83%BD.xlsx) |

设计底板时先看[核心板 J1 引出图（第 4 页）](../public/hardware/mcore-t113iw-core-v1.pdf#page=4)，再用[在线引脚表](mcore-t113i/pinout.md)检索所需外设。查看器件在实物上的位置，请进入[核心板介绍](mcore-t113i.md)。

## DevKit 底板原理图

官方文件为 [DshanPI-mCore-T113iW-DevKit_SCH_V1.pdf](https://dl.100ask.net/Hardware/MPU/mCore-T113iW/DshanPI-mCore-T113iW-DevKit_SCH_V1.pdf)。它与本站现有的 [TEST PLUS V1.1 原理图副本](../public/hardware/test-plus-v11.pdf)逐字节相同，共 7 页，图内日期为 **2026-08-01**；文件名不同不代表接线版本发生改变。

| 要查什么 | 在哪里 |
|---|---|
| LED 指示灯 | [第 1 页：LED](../public/hardware/test-plus-v11.pdf#page=1) |
| AW8010 功放、J4/J5 扬声器 | [第 2 页：AUDIO](../public/hardware/test-plus-v11.pdf#page=2) |
| DC1、SW3，12 V / 5 V / 3.3 V 电源 | [第 3 页：POWER](../public/hardware/test-plus-v11.pdf#page=3) |
| USB Host、USB3 下载/UART0、RESET/FEL、J3/J6 扩展 | [第 4 页：SYSTEM](../public/hardware/test-plus-v11.pdf#page=4) |
| 核心板 140 脚在底板上的网络连接 | [第 5 页：INTERFACE](../public/hardware/test-plus-v11.pdf#page=5) |
| J9 MIPI DSI、J7 SPI LCD、J2 TF 卡槽 | [第 6 页：MIPI_LCD & SPI_LCD](../public/hardware/test-plus-v11.pdf#page=6) |
| RTL8211F 与 J12 以太网 | [第 7 页：GMAC1](../public/hardware/test-plus-v11.pdf#page=7) |

实物位置、串口交叉接线和 J9 详细针脚见 [TEST PLUS / DevKit V1.1 主板页](test-plus-v11.md)。

## 显示模块、系统镜像与 SDK

| 资料 | 存放位置与入口 |
|---|---|
| DSI_TFT_D320C2403_V11 模组 | [单页原理图](../public/hardware/dsi-tft-d320c2403-v11.pdf) · [接口定义](d320fpc2403.md) · [配套 R4 文件说明](../systems/d320-carplay/downloads.md)。本站副本隐藏页脚本机目录，保留电路、文件名和日期 |
| LT9611 HDMI 模块原理图 | [本站 PDF](../public/hardware/hdmi-lt9611-v10.pdf) · [模块接线说明](lt9611.md)；不在上述三个文件的目录内 |
| HDMI / CarPlay 镜像及同版本差异 SDK | [该系统下载页](../systems/hdmi-carplay/downloads.md)指向对应 GitHub Release；镜像与配套差异 SDK 在同一版本附件中 |
| D320 无线接收屏 | [KVM Display R2 镜像、应用和差异 SDK](../systems/kvm-display/downloads.md) |
| 历史 LVDS 适配资料 | [LVDS 系统版本与源码](../systems/lvds/downloads.md)，按历史底板及屏幕版本阅读 |
| Tina5 SDK 基础包 | [论坛下载入口](https://forums.100ask.net/t/topic/7393)，再按所选系统的开发教程应用配套差异包 |

上述官方硬件目录目前没有列出 PCB 工程、封装库或芯片数据手册；后续新增文件后再补对应入口。硬件 PDF 与引脚表不是系统镜像，不能直接放进烧录工具。
