# KVM Display 本地自检

本页适用于已装 **KVM Display R2 的 T113i D320 接收板**。先检查本地解码、显示和声音，再接通无线图传。以下为新镜像预期结果，完整实板验收状态见[验证记录](validation.md)。

## 1. 确认启动与无线口

在接收板 UART0 的 root Shell 执行以下命令。使用中的板子先读状态，已有会话时不要再运行演示。

```sh
kvm-display inspect
kvm-display status
ip addr show dev wlan0
```

- 识别本版系统和 `wlan0`。首次上电且未导入身份时，显示端应处于 `Ready to pair`。设备不会凭公共镜像自动连到其他发送端。
- 图传专用口不应出现 `inet` 或 `inet6` 地址。若地址由其他服务分配，先请维护者处理网络配置，不要直接清空在用的管理接口。
- 没有 `wlan0` 时，先检查 D80 实装、SDIO 枚举和驱动固件。可在接收板运行 `dmesg | grep -iE 'aic|mmc|sdio'`，只在本机查看原始记录。

## 2. 先运行离线自检

```sh
kvm-display selftest
```

检查末尾统计中是否有 `DSAV dry=1 video=120 idr=4 audio_decoded=100 pcm_written=0`，并确认返回 `PASS`。自检使用本地样本，`dry=1` 表示不向声卡写入，不能据此验收屏幕和实际声音。若不通过，请先查程序、样本文件和镜像版本。

## 3. 检查屏幕和两路扬声器

确认 J4、J5 已按[接线图](wiring.md)安装，并注意演示会发声。保持无线会话关闭，再执行以下命令。

```sh
kvm-display demo
```

样片持续两秒。观察黄色方块是否沿网格从左向右移动，第一秒听左声道 440 Hz，第二秒听右声道 660 Hz。样片内容已在电脑端解码核对，实板还需现场观察和试听。

画面异常时查 `cat /sys/class/disp/disp/attr/sys`，确认输出为 1024 × 768。需要重插 J9、P1 时先断开所有电源。声音异常时先核对两路喇叭和 `cat /proc/asound/cards`，再查看播放日志有没有写入错误或声卡欠载。

本地播放正常后继续[双板配对与图传](use.md)。
