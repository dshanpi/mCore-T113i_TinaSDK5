# 烧录 D320 R4 到 SPI NAND

适用于 **TEST PLUS V1.1 + W25N02KV 256 MiB**。已装 R4 的用户先看 [启动检查](quickstart.md)。整机烧录会重建分区，会丢失板上未备份的数据，包括可能已有的设备身份和手机配对。若需保留原演示能力，先由维护者在本地确认备份和恢复办法。

## 1. 在电脑上准备工具

1. 按 [接线图](wiring.md) 确认 J9 接的是 D320 的 P1，底板使用 DC1 配套 12 V 电源。先取出启动 TF 卡，避免复位后从其他介质启动。
2. 按 [文件校验](downloads.md) 核对 `T113i_TEST_PLUS_D320_CarPlay_R4.img`。这是全志 IMAGEWTY 整机包，本教程只走 FEL 写入 SPI NAND，不能直接用 `dd` 写成 TF 启动卡。
3. 安装适合电脑系统的 [LYNX Imager](https://github.com/dshanpi/lynx-imager/releases)，按所选版本的说明准备 USB 驱动。将能传数据的 USB 线接到底板 **USB3 / USB OTG+UART0**，打开 SW3。
4. 有调试串口时，在电脑上选择实际串口号，设置 **115200、8N1、无流控**。一个串口只由一个终端打开，普通 Type-C 线只能负责 USB 下载，读串口另需 [SBU 调试转接](wiring.md)。

## 2. 进入 FEL 下载模式

**推荐使用按键**，空白板、操作系统无法登录或从其他固件切换时均可先用此方法。

1. 按住底板右侧的 **FEL1**。
2. 短按左侧 **AP_RST1 / RESET**，松开 RESET。
3. 再松开 FEL1，观察 LYNX 的下载设备列表。

**已运行本项目 Tina 系统且串口可登录时**，也可以在板端 Shell 设置下次启动进入 FEL 的标志。该路径只适用于下列节点存在的固件。

```sh
flag=/sys/devices/platform/soc@3000000/7090000.rtc/flag
if [ -w "$flag" ]; then
    echo efex > "$flag" && cat "$flag"
else
    echo "Use FEL and RESET buttons"
fi
```

只有读回 `0x5a` 才在同一终端执行以下命令。若路径不存在或读数不同，改用按键，不要改写其他寄存器。

```sh
sync
reboot
```

**继续条件**是电脑识别到当前板的 FEL 下载设备。能打开串口或看到 USB 供电灯，都不能替代这一步。若未识别，检查 USB3、数据线、供电和下载驱动，再按上面的按键顺序重试。

## 3. 在 LYNX 写入

| 项目 | 本次选择 |
|---|---|
| 产品 | 实测 LYNX 的产品项为 `T113-Pro · SPI NAND`，以匹配本板的 SPI NAND 配置为准 |
| 设备 | 实际连接这块板的 USB 下载口。多台设备时，先通过插拔目标板下载线确认端口 |
| 镜像 | 文件名以 `D320_CarPlay_R4.img` 结尾，校验值与 [R4 文件页](downloads.md) 一致 |
| 介质 | W25N02KV，256 MiB SPI NAND |

只有目标板唯一、存储介质和容量都匹配时才启动烧录。写入中不要拔线或断电。工具报告成功后等板子从 NAND 启动。若仍留在下载模式，确认 FEL 键已松开，在写入已结束的前提下短按一次 RESET。

## 4. 确认启动的是新系统

接了 UART0 时，等串口出现 `t113i-d320-carplay login:`，按该板维护者提供的登录方式进入 Shell。R4 测试系统使用 `root` 账户。执行

```sh
cat /etc/t113-test-release
fbset
```

首行应包含 `D320FPC2403 CarPlay demo R4`，来源应以 `a2e811e` 开头。显示参数应为 `1024x768-58`。裸机首次上电进入 Qt 的 CarPlay 连接窗口，未配置身份时可先做本地测试。

- 仍出现五个靶标或旧版本名称，检查所选 IMG、启动介质和下载设备，先别重复刷。
- 版本正确但灰屏，按 [屏幕排查](troubleshooting.md) 检查时序。
- 已看到连接窗口，进入 [板端自检](quickstart.md)。
