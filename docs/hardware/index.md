# 硬件资料

先按手上的核心板、底板和显示设备查规格与接口，再选择对应系统。硬件名称相同但底板修订、NAND 容量或显示接口不同，镜像也可能不同。

## 对照实物找硬件

<div class="hardware-photo-grid">
<section>

### mCore-T113i 核心板

[![独立 mCoreW-T113i V1.0 核心板实物](../public/images/mcore-t113iw-core-board.png)](mcore-t113i.md)

[查看核心板规格与接口](mcore-t113i.md)

</section>
<section>

### DevKit V1.1 主板

[![已焊接核心板的 mCore-T113iW DevKit V1.1 主板实物](../public/images/mcore-t113iw-devkit-v11.png)](test-plus-v11.md)

[查看主板接口与接线](test-plus-v11.md)（配套 TEST PLUS V1.1 原理图）

</section>
</div>

## 核心板

| 硬件 | 本页能查到什么 |
|---|---|
| [mCore-T113i 核心板](mcore-t113i.md) | 已记录的处理器、内存与存储配置；不同底板对应的系统入口 |
| [140P 引脚与复用查询](mcore-t113i/pinout.md) | 点实物四边筛选、搜索焊盘/GPIO/功能、查看源表行号、导出 CSV |
| [原理图与硬件资料](resources.md) | 核心板 PDF、底板 PDF、原始 XLSX 及官方文件所在位置 |

## 底板

| 硬件 | 用途与版本 |
|---|---|
| [TEST PLUS V1.1](test-plus-v11.md) | D320 与 HDMI 共用的底板；J9 显示、下载与调试、网络、扩展和扬声器接口 |
| [2026-12-07 旧 LVDS 底板](lvds-board.md) | 历史 M238 屏幕组合；J3/U15 接线、DEBUG1、背光与版本边界 |

## 显示模块与屏幕

| 硬件 | 接口与配套 |
|---|---|
| [3.2 英寸 D320 触摸屏](d320fpc2403.md) | 1024 × 768，四通道 MIPI DSI，底板 J9 接模组 P1，GT9xx 触摸 |
| [HDMI_LT9611_V10 模块](lt9611.md) | 接收 TEST PLUS 的四通道 MIPI DSI，输出 HDMI 视频 |
| [AUO M238HVN03.3 23.8 英寸屏幕](m238hvn03.md) | 1920×1080 双路 LVDS 裸屏；配合旧 LVDS 底板和外置背光驱动 |

## 按组合选择系统

| 已记录的组合 | 系统与教程 |
|---|---|
| mCore-T113i＋512 MiB DRAM＋W25N02KV 256 MiB SPI NAND＋TEST PLUS V1.1＋LT9611 | [HDMI / CarPlay 系统](../systems/hdmi-carplay/index.md) · [接线教程](../systems/hdmi-carplay/wiring.md) |
| mCore-T113iW＋512 MiB DRAM＋W25N02KV 256 MiB SPI NAND＋TEST PLUS V1.1＋D320 | [D320 触摸屏 CarPlay](../systems/d320-carplay/index.md) · [接线教程](../systems/d320-carplay/wiring.md) |
| mCore-T113iW＋512 MiB DRAM＋W25N02KV 256 MiB SPI NAND＋TEST PLUS V1.1＋D320＋AIC8800D80 | [KVM Display R2](../systems/kvm-display/index.md) · [无线接收屏场景](../scenarios/kvm-display/index.md) |
| T113-i 核心板＋512 MiB SPI NAND＋2026-12-07 旧底板＋M238HVN03.3 | [历史 LVDS 系统](../systems/lvds/index.md) |

想先了解能做什么，可从 [应用场景](../scenarios/index.md) 开始。EinkOS 的板型和屏幕支持以 [其官方文档](https://dshanpi.github.io/EinkOS/) 为准；这里没有将 TEST PLUS 列为已完成墨水屏适配的硬件。
