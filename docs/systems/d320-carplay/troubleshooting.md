# D320 故障排查

先分清故障发生在**上电、Qt 首页、手机连接、视频出现后**的哪一步。前两步不需要手机。以下命令在板端串口 Shell 中执行，先保留现场，不要反复刷机或清除配对。

## 上电后没有画面

| 现象 | 先检查 | 怎么判断 |
|---|---|---|
| 整机无反应 | DC1 的配套 12 V 电源、SW3、USB3 串口接法与 115200 8N1 | 普通 USB 下载线不能直接代替 UART0 调试转接。若只识别到 FEL，先松开 FEL1，确认烧录结束再复位 |
| 有串口启动日志，无背光 | [J9 → P1 接线](wiring.md)、PB11/PWM2、亮度 | 关电源并拔掉 USB 后再动排线。仅靠 1、30 脚都导通无法判断方向 |
| 背光亮，灰屏或只有几条纵向色带 | 版本、`fbset` 和 IRQ 增量 | 核对行总长。R3 的错误计数停止增长后仍会灰屏 |
| 出现五个靶标和色条 | `cat /etc/t113-test-release` 和自启项 | 这是显示诊断程序。检查是否选了内核构建中间生成的 `pack-d320-r1` |
| Qt 首页正常，打开手机才异常 | [连接状态](use.md) 和视频层 | 先检查接收端，再检查视频和 Qt 切换，保留配对 |

```sh
cat /etc/t113-test-release
fbset
dmesg | grep -iE 'd320|dsi0 pll|gt9|goodix' | tail -n 18
grep -E 'fps:|irq:|ch\[' /sys/class/disp/disp/attr/sys
if [ -r /sys/kernel/debug/pwm ]; then
    grep 'pwm-2' /sys/kernel/debug/pwm
fi
```

R4 默认亮度 50/255。测试时 PWM2 显示 `enabled`、周期 20000 ns（50 kHz）、高电平 3984 ns。该值来自驱动配置，不能证明屏端已有电压。若 `debugfs` 未挂载，最后一项不会输出，先用 `backlight` 字段辅助判断。

### 怎样从 fbset 看出刷错时序

`timings` 的第一项是像素周期，单位 ps。水平总长为有效宽度加左边距、右边距和行同步宽度。R4 的 `20000 20 24 20 6 8 2` 对应 **1024 + 20 + 24 + 8 = 1076**。总行数为 **768 + 20 + 6 + 2 = 796**。

- 如果频率约 28.7 Hz，先查是否还在 R1 或 R2 系列。若是 50 MHz、行总长 1050，优先核对 R3 旧设备树。
- 如果版本文字写 R4，参数却不符，按 [编译与打包](build.md) 用 `fdtget` 查编出的 DTB，并比对整机包中 U-Boot 与内核两处 DTB 的哈希。
- 如果已经是 1076，再按 [自检](quickstart.md) 采两次 IRQ 和错误计数。中断不增长时先检查显示是否初始化。中断正常但画面异常时，先断电复查排线及模组版本，再对照 [交替色块](validation.md)。不要照抄其他平台的寄存器值。

## 竖纹、重影、闪回首页

1. 关掉连接弹窗，在 Qt 首页观察图标和文字。区分整屏明暗变化、能看见底下的 Qt、文字边缘重复三种现象。
2. 在静态图案上看相邻两行是否确实不同。若全部连成纵条，记录行总长和屏幕版本。若静态清晰，拖动地图后停住，记录竖纹是否随内容移动、停下后多久消失。
3. 若只有手机视频播放时露出 Qt，采集下面的进程和图层状态。Qt 进程在投屏时可以继续存在。R2a 起接收端会避免仅因 SPS 等级变化就重建播放器，视频播放时 Qt 暂停绘制。检查是否混装旧应用。

```sh
pidof m238-drive
pidof t113-wireless
[ ! -r /run/t113-wireless/state ] || cat /run/t113-wireless/state
grep -E 'fps:|irq:|ch\[0\]' /sys/class/disp/disp/attr/sys
```

`streaming` 时核对视频层的 `fb`、`crop`、`frame`。按本屏配置应为 1024 × 768。短片结束时播放器日志计数与提交数可能不同，判断依据见 [视频层实测](validation.md)。

## 点不到、方向反了或只能操作 Qt

```sh
grep -A 6 -i 'gt9' /proc/bus/input/devices
grep -iE 'gt9|goodix|touch' /proc/interrupts
```

- **没有输入节点**。核对 [J9 的 26～29 脚](../../hardware/d320fpc2403.md) 和 GT9xx 初始化日志。PE17 在这套组合负责触摸复位，切勿套用 HDMI 桥片配置。
- **有节点，Qt 也点不动**。在首页点击几个不同位置，再看中断计数。中断名称未必包含 `gt9`，可用 `cat /proc/interrupts` 前后对照。若系统带 `evtest`，可对实际的 `eventN` 做不独占的坐标测试，按 Ctrl+C 退出。节点号以本板为准。
- **点击有响应但方向或位置不对**。先在 Qt 上测试四角和中心，确认坐标轴是否交换或反向。Qt 正常、投屏异常时，检查手机视频尺寸和触摸转发缩放，避免同时在驱动与应用翻转坐标。

## 找不到车、配对后没有视频

先执行 [无线自检](quickstart.md) 和 [连接状态命令](use.md)，然后从最后成功的步骤往下查。

| 最后看到的状态 | 下一步 |
|---|---|
| `wifi-unavailable` 或 `bluetooth-unavailable` | 检查 `wlan0`、`hci0` 和 `lsmod`。自己编译过内核时核对模块的 vermagic 与 `uname -r` |
| 无线 `ready` 但新手机搜不到 | 蓝牙发现约 5 分钟后关闭。在板端重新开放发现，再从 iPhone 的 CarPlay 车载页面查找 |
| 蓝牙已配对，提示“演示设备尚未初始化” | 需要该板的独立设备配置。保留配对并联系设备提供方 |
| SDP 或 RFCOMM 返回 `Host is down` | 先确认原手机在附近、已解锁并开启蓝牙。手机离开时重试结束，接收进程可退出。手机回来后从已有车辆重连 |
| `authenticated` 或 `wifi` 停留很久 | 保持手机 Wi-Fi 开启，用 `iw dev wlan0 station dump` 在本地看是否关联，查看手机授权提示。只看到热点名称仍无法判断是否已入网 |
| `streaming` 但黑屏 | 查视频层与 Qt，确认本地静态画面是否正常。若本地也不正常，返回本页最上方 |

## 无声、USB 反复断开

```sh
cat /proc/asound/cards
ls /etc/init.d/S47testplus-audio
dmesg | grep -iE 'usb .*disconnect|new (full|high)-speed|usb hub' | tail -n 16
```

本板走模拟音频和板载功放。先核对 `audiocodec` 和音频启动脚本，再断电检查 [J4/J5 扬声器](../../hardware/test-plus-v11.md#j4j5-扬声器)，最后用低音量曲目试听。如果仅开机时出现几次 USB Hub 重枚举，记录下游设备最终是否可用。若一直断开，断电后移除非必要 USB 附件，对照独立供电下的现象。R4 尚未确认这项异常的原因。

## 反馈问题时带上什么

请提供底板和模组版本、系统版本、`fbset`、两次 IRQ 和错误计数、异常发生在哪一步，以及只拍屏幕的局部照片。手机问题再注明 iOS 版本和最后一条界面提示。提交前去掉设备地址、配对数字、网络密码和个人信息，不要上传完整运行目录、身份文件或原始串口日志。
