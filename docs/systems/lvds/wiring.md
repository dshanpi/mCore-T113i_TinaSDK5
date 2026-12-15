# LVDS 接线与点亮检查

适用：2026-12-07 版 LVDS 底板、mCore-T113i、512 MiB SPI NAND、AUO M238HVN03.3 和历史实测的外置背光驱动板。针脚来自 [历史分支 README](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/61dee1afa1e2ab243f36af56444d52bdc6788274/README.md)，不能直接用于 TEST PLUS 底板。

第 1～3 节用于核对硬件；第 4 节要求板上**已有能启动的匹配 LVDS 系统**。只有硬件时，可先核对接线，再到 [历史材料页](downloads.md) 取得源码；当前没有配套镜像可供首次烧录，不能直接进入点亮检查。

## 1. 断电核对屏线

先确认 [底板](../../hardware/lvds-board.md) 与 [屏幕](../../hardware/m238hvn03.md) 版本。历史实测排线使用 **上接触面**，屏端为反序映射。接线前认准连接器的 1 脚标记，再在断电状态用通断档逐对确认；排线翻面会改变观察方向。

U15 是底板屏座，每路有四对数据和一对时钟。下表每个针脚单元格都按 **正端 / 负端** 排列：

| LVDS 功能 | U15 正 / 负 | 实测排线的屏端正 / 负 |
|---|---|---|
| LVDS0 数据 0 | 29 / 30 | 2 / 1 |
| LVDS0 数据 1 | 27 / 28 | 4 / 3 |
| LVDS0 数据 2 | 25 / 26 | 6 / 5 |
| LVDS0 时钟 | 22 / 23 | 9 / 8 |
| LVDS0 数据 3 | 20 / 21 | 11 / 10 |
| LVDS1 数据 0 | 18 / 19 | 13 / 12 |
| LVDS1 数据 1 | 15 / 16 | 16 / 15 |
| LVDS1 数据 2 | 12 / 13 | 19 / 18 |
| LVDS1 时钟 | 10 / 11 | 21 / 20 |
| LVDS1 数据 3 | 8 / 9 | 23 / 22 |

U15 的 1、2、3 脚经 L1 接屏逻辑电源 5 V，对应屏端 30、29、28 脚；U15 的 14、17、24 脚为地。这里只描述已记录的旧板走线，供电前仍需确认实际屏型号和线缆端序。

SoC 使用 PD0～PD9 的 LVDS0 与 PD10～PD19 的 LVDS1，均为 MUX 3。旧板禁用 SPI1 以释放第二路 LVDS；不能同时把这些引脚当作当前 HDMI 系统的 SPI1 扩展使用。

## 2. 单独确认背光

屏逻辑电源和 LED 背光电源是不同部分。历史实屏使用外置背光驱动板，不能从“LVDS 已有信号”推断背光电路已完成适配。

旧板记录的背光控制为 PD22 / PWM7，经 J3.34、R75、R58 接 OB3350 第 8 脚；R6 最终设备树的 `lcd_backlight=0`。外置背光板的输入电源和 LED 输出必须按该板与屏幕的资料连接，本仓库没有给出可套用于任意背光板的电源针脚表。

## 3. 接 DEBUG1 串口

DEBUG1 使用 **UART3 / Linux `ttyS3`，115200 8N1，3.3 V 电平**。

| DEBUG1 | USB 串口模块 |
|---|---|
| 2 脚，PB6 TX | RX |
| 3 脚，PB7 RX | TX |
| 4 脚，GND | GND |

模块电源针留空。这一串口位置与 TEST PLUS 的 UART0 不同。

历史下载口是 **U16 USB Device**：需要进入 FEL 时，接电脑后按住 K1，短按并松开 K2，再松开 K1。只有持有硬件与来源均匹配的旧版整机镜像时才使用其烧录流程；当前没有可替代的 LVDS 配套 Release 下载，见 [材料说明](downloads.md)。

## 4. 在已有匹配系统上检查显示

完成前面的接线核对，并确认匹配的旧 LVDS 系统已经启动后，在 **DEBUG1 连接的板端 Linux 串口终端**执行以下命令。它们不在电脑的 PowerShell 或开发主机上运行。

先记录系统和显示状态：

```sh
cat /proc/cmdline
tr -d '\0' </proc/device-tree/chosen/firmware-id
cat /sys/class/disp/disp/attr/sys
```

R9 由旧 R6 镜像重新封装，设备树的 firmware-id 仍可能显示 R6，需要结合界面“系统信息”和 `/usr/bin/m238-drive` 判断版本。

需要检查色条时先停下当前 Qt 界面：

```sh
/etc/init.d/S99m238lvds stop
m238-lvds-test normal
m238-fb-bars --rgb
```

该操作会中断当前界面。观察屏幕，正常画面应有正确颜色、无明显条带或左右通道异常；只有背光发亮不能证明 LVDS 数据正确。检查完后，在同一板端终端恢复界面：

```sh
/etc/init.d/S99m238lvds start
```

恢复 Qt 界面后，本页的显示基础检查完成。需要修改屏参或界面时，继续 [LVDS 源码开发](development.md)；没有匹配系统时，下一步是 [取得历史源码与开发资料](downloads.md)。返回 [LVDS 系统概览](index.md)。
