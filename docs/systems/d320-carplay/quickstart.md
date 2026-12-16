# D320 开机与板端自检

**已经装好 R4 的用户从这里开始。** 这几步不用 iPhone，也不用先配置设备身份。没有串口也能先完成第一步。下方代码均在开发板 Linux 串口终端运行，接线和登录见 [接线](wiring.md) 与 [烧录后的首次启动](install.md)。

## 1. 先看画面，再试触摸

打开底板电源，等待 Linux 启动。看到 CarPlay 窗口后，点右上角 **×**，再点首页左下方的 **CarPlay**。两次操作应分别回到首页、重新打开窗口。

![1024 × 768 的 Dshan Drive 首页布局，左侧第一项是 CarPlay](../../public/images/d320-home.png)

这是 Qt 首页布局预览。测试时看四角是否完整、字的边缘有无重复竖线、点左侧卡片会不会误开相邻卡片。若画面正常但点击无效，继续第 3 步。若是彩条加五个靶标，先查版本，那是独立的显示诊断程序。

## 2. 对照系统版本与屏参

```sh
cat /etc/t113-test-release
fbset
pidof m238-drive
grep -E 'fps:|irq:' /sys/class/disp/disp/attr/sys
```

| 检查 | R4 实测参考 |
|---|---|
| 版本文件 | `D320FPC2403 CarPlay demo R4`，源码 `a2e811e…` |
| 显示模式 | `1024x768-58`，50.000 MHz，约 58.377 Hz |
| `geometry` | `1024 768 1024 1536 32`，1536 是双缓冲虚拟高度 |
| `timings` | `20000 20 24 20 6 8 2`，依次为像素周期 ps、左、右、上、下、行同步、场同步 |
| Qt 进程 | `pidof` 返回至少一个数字 |
| 亮度 | 这版默认 `backlight( 50)`，范围 0～255 |

`fbset` 显示的是配置。再用下面两次采样看显示控制器是否工作。

```sh
for i in 1 2; do
    cut -d' ' -f1 /proc/uptime
    grep 'irq:' /sys/class/disp/disp/attr/sys
    [ "$i" = 2 ] || sleep 10
done
```

R4 在约 10 秒内应增加约 584 次 IRQ。用两次的 IRQ 差除以运行时间差估算刷新率。观察 `err` 是否持续增长，启动阶段一次历史计数可与持续增长区分。**屏幕上还必须能看到完整文字或图案。** 如果中断增长但仍是灰屏，见 [消隐时序与灰屏排查](troubleshooting.md)。

## 3. 检查触摸控制器

```sh
grep -A 6 -i 'gt9' /proc/bus/input/devices
dmesg | grep -iE 'gt9|goodix|touch' | tail -n 12
```

应出现 `gt9xxnew_ts` 和含 `event` 的 Handlers 行。测试板是 `event2`，其他配置可能重新编号。没有节点时回查 J9 的 26～29 脚。已枚举但点不动时，先用首页左右分开的控件验证，再查 [触控排障](troubleshooting.md)。只有枚举记录还不能确认触摸坐标正确。

## 4. 检查无线与音频设备

```sh
cat /run/t113-demo/state
iw dev wlan0 info | grep -E 'type|channel'
bluetoothctl show | grep -E 'Powered:|Discoverable:|Pairable:'
pidof t113-discover
cat /proc/asound/cards
```

- `ready` 表示演示服务准备完成。实测无线接口为 `type AP`，使用 5 GHz 信道 36。信道可能随配置变化。
- 蓝牙应为 `Powered: yes`。约 5 分钟后 `Discoverable` 和 `Pairable` 可以同时变为 `no`。需要新配对时在界面重新开启发现。
- 声卡列表应包含 `audiocodec`。仅看到声卡还不能证明扬声器有声。外接喇叭前先断电并按 [J4/J5 定义](../../hardware/test-plus-v11.md#j4j5-扬声器) 接线。

没有配置身份的板子可以在这里结束自检。已完成设备配置的用户可继续 [无线 CarPlay 使用](use.md)，想改界面则直接进 [开发入门](development.md)。
