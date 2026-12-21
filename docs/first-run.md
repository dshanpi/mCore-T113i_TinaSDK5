# KVM Display R2 上手教程 · 从接线到第一帧

用 **A133 DsKVM** 采集电脑的 HDMI 画面和声音，用 **T113i** 在 D320 上显示画面、从底板喇叭播放声音。先播放接收板内置的两秒样片，再连接 A133，这样遇到黑屏或无声时更容易定位问题。

> **R2 是预发布版，整机镜像还没有烧录到实板验收。** 下文列出应观察到的结果。已有接收板的临时程序曾出现丢帧和声卡欠载，见[验证记录](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/validation/)。本版只接收音视频，暂不回传键鼠。

| 手上的设备 | 从哪里开始 |
| --- | --- |
| 只有 T113i、屏和喇叭 | 完成第 1～3 步。无需 A133 就能看测试图、听左右声道 |
| T113i 已装 R2，首次连接 A133 | 从第 3 步自检开始，先确认两板没有在用的图传任务 |
| 同一对板已完成登记 | 跳过生成和导入身份。检查第 5 步的 A133 程序，再按第 6 步启动 |
| 已有画面，想排查卡顿 | 直接看第 7、8 步，对照顶部状态栏与本次会话计数 |

## 1. 接好屏、喇叭和视频源

**断电后操作。** 对照[带插座定位的接线图和原理图](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/wiring/)，先找到 TEST PLUS V1.1 上的 J9、J4、J5 和 USB3。

| 连接 | 操作 |
| --- | --- |
| T113i → 屏 | J9 经配套 30 芯排线接 D320 转接板 P1，屏体接转接板 J1。裸铜面对准插座触点，按原理图核对同号针脚 |
| T113i → 喇叭 | J4、J5 各接一只配套喇叭。两路负端不要接地或互连 |
| 电脑 → A133 | HDMI 输出接 A133 的 HDMI IN。给两块 AIC8800D80 SDIO 接好 5 GHz 天线。测试时让两端相距约一米、无遮挡 |
| 维护电脑 → 两板 | 准备独立的本地 root 终端。T113i 用 3.3 V UART0、115200 8N1、无流控。普通 USB 下载线不提供 UART0，串口接法见接线图 |

首次配对还需要可信的 Linux 电脑、Python 3 和能分别向两板私密传送文件的维护通道。后文以板端已挂载的可信介质为例。图传接口不用来拷文件。串口能登录不代表可以直接传文件，接收镜像未预装 `rz` 或 `scp`。

## 2. 只给 T113i 写入 R2

先核对 **mCore-T113iW、512 MiB DRAM、W25N02KV 256 MiB SPI NAND、TEST PLUS V1.1、D320FPC2403 MIPI 1024×768**。128 MiB NAND、LT9611 和 LVDS 组合不适用。整机写入会覆盖原系统和身份，请先备份。**A133 保留原 DsKVM 系统。**

在[同一份 R2 预发布](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/kvm-display-r2-20261221)中下载下列文件。已有 R2 时可跳过写入。只做接收板自检时可暂不下载应用包。

| 文件 | 给谁用 |
| --- | --- |
| `T113i_D320_KVM_Display_R2.img` | LYNX Imager 写入 T113i |
| `DsKVM_Direct80_R2_Apps.tar.gz` | Linux 电脑生成登记文件，A133 运行其中的 `tx`。T113i 镜像已内置 `rx` |
| `SHA256SUMS` 和 `release.json` | 核对文件及版本。要修改源码时再取[差异 SDK](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/development/) |

在 **Linux 下载目录**里运行。只下载部分附件时，务必确认每个所需文件名都在输出中且显示 `OK`。Windows 校验方法见[下载页](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/downloads/)。

```sh
sha256sum --ignore-missing -c SHA256SUMS
```

按[烧录步骤](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/install/)连接 USB3，配套电源上电。按住 FEL1，短按并松开 RESET，再松开 FEL1。用 [LYNX Imager](https://github.com/dshanpi/lynx-imager/releases) 确认唯一目标是这块 T113i 的 256 MiB SPI NAND，选取上表的 `.img`。等待写入完成后从 NAND 启动。未登记的板子应显示 `Ready to pair`。

## 3. 先单独验证屏幕和声音

**T113i 终端**中逐条运行。遇到失败先停在当前步骤。已在直播时不要启动演示。

```sh
kvm-display inspect
kvm-display status
kvm-display selftest
```

- `inspect` 应显示 `T113i D320 KVM Display R2`、构建提交以 `8d501c77` 开头、无线文件校验通过、`wlan0 addresses 0` 和声卡列表。
- 新板 `status` 应显示 `UNPAIRED`。`PAIRED` 仅表示本机已有登记文件。
- `selftest` 预期出现 `video=120 idr=4 audio_decoded=100 pcm_written=0` 和 `PASS offline DSAV and Opus`。这一步不会出声。

然后让 **T113i** 实际播放两秒测试片。喇叭会短暂发声。

```sh
kvm-display demo
```

看网格上的黄色方块是否从左向右移动。第一秒左声道播放较低的 440 Hz，第二秒右声道播放较高的 660 Hz。测试片内容已在电脑端解码核对。实板若没有画面或只有一边响，先按[本地自检](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/quickstart/)排查，暂时不用调无线。

## 4. 首次登记，先核对两块板

在 **A133 和 T113i 各自的终端**执行一次。只在本地记录两块板的地址。出现 `profile present` 时先核对是否是原配对，避免重复登记。

```sh
cat /sys/class/net/wlan0/address
ip addr show dev wlan0
if test -s /etc/dskvm-raw-lab/link.json; then
    echo "profile present"
fi
if test -e /proc/sys/net/ipv6/conf/wlan0/disable_ipv6; then
    cat /proc/sys/net/ipv6/conf/wlan0/disable_ipv6
fi
```

使用两个互不相同且稳定的 `wlan0` 单播 MAC，勿用 P2P 发现地址。两端图传口都应无 `inet`、`inet6`、网桥和 DHCP 客户端。若有 IPv6 开关，值应为 `1`。维护 A133 时保留有线管理。无线口在用或承载管理连接时不要直接清除地址。

先确认没有其他无线会话占用接口。若由 A133 的配套发现服务管理，启动脚本会尝试临时接管。接管后两端 `wlan0` 都要处于 `down` 才能启动专用无线服务。旧配置 `/etc/dskvm/enabled`、`/etc/dskvm/link.json` 或 `/overlay/dskvm/sta.conf` 也会阻止启动。发现这些文件时先核实原服务用途，保留原配置。

在 **A133** 核实 HDMI 采集和[本机媒体服务要求](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/use/)。需要 `wpa_cli` 和专用的 `presence-wpa`。录制、回放、推流或已有拉流仍在使用时，等原任务结束再测试。

```sh
command -v wpa_cli
test -x /usr/lib/dskvm-presence/presence-wpa && echo "presence-wpa OK"
```

在 **可信 Linux 电脑的交互式 root Bash** 中进入下载目录。先将已校验的应用包解压到新目录，确认内部文件均显示 `OK`。已登记但需要重新准备 A133 程序时也可执行这一段。

```sh
umask 077
tar xzf DsKVM_Direct80_R2_Apps.tar.gz
cd DsKVM_Direct80_R2_Apps
sha256sum -c SHA256SUMS
```

**仅在两端都未登记时**，留在刚才的目录运行。目录 `/root/kvm-pair` 必须尚不存在且位于 Git 仓库之外。

```sh
read -r -p 'A133 wlan0 MAC ' TX_MAC
read -r -p 'T113i wlan0 MAC ' RX_MAC
python3 -B tools/rawpair.py /root/kvm-pair "$TX_MAC" "$RX_MAC"
```

在 `TX code` 和 `RX code` 提示下输入同一个七位确认码。工具一次生成一对身份文件，使用独立随机数。**同一个码再运行一遍也会生成不同的身份。** 请离线保管同一批次的两份文件。若只有一端丢失身份，先查原配对备份，不要单独重新生成。

## 5. 分别拷贝文件并导入

通过可信介质分别把下表中的文件送到对应板卡。下文假定每块板的介质已挂载到 `/mnt/secure`，执行 `cat /proc/mounts` 在本机核对。实际挂载点不同时替换命令里的路径。不要把两份身份放到同一块板，也不要在串口粘贴文件内容。

| 接收文件的板 | Linux 电脑上的来源 | 该板介质上的路径 |
| --- | --- | --- |
| T113i | `/root/kvm-pair/rx.json` | `/mnt/secure/rx.json` |
| A133 | `/root/kvm-pair/tx.json` | `/mnt/secure/tx.json` |
| A133 | 解压目录下的 `tools/install-pair.sh` | `/mnt/secure/install-pair.sh` |
| A133 | 解压目录下的整个 `tx` 文件夹 | `/mnt/secure/tx/run.sh` 等 7 个文件 |

**在 A133 准备发送程序。** 重启后若 `/tmp/kvm-tx` 已消失，只需重新拷贝这 7 个文件。目录已存在时先确认来源和版本，避免覆盖正在运行的会话。

```sh
(
  set -eu
  umask 077
  mkdir -m 700 /tmp/kvm-tx
  cd /tmp/kvm-tx
  for f in d81 direct rf80 livefeed run.sh group.sh signal.sh; do
    cp "/mnt/secure/tx/$f" .
    chmod 700 "$f"
  done
  ls -1
)
```

**以下两段仅首次导入时执行。** 使用本机 root 终端。若临时目录已经存在或安装器拒绝写入，先停下核对旧身份和目录权限。不要删除原有 `link.json`。

**T113i 接收板**只导入 `rx.json`。

```sh
(
  set -eu
  umask 077
  mkdir -m 700 /run/kvm-import
  cp /mnt/secure/rx.json /run/kvm-import/rx.json
  chmod 600 /run/kvm-import/rx.json
  kvm-display pair /run/kvm-import/rx.json
  rm /run/kvm-import/rx.json
  rmdir /run/kvm-import
  kvm-display status
)
```

**A133 发送板**只导入 `tx.json`。下例要求 `/tmp` 是 root 所有、带粘滞位的真实临时目录。若为符号链接，请把下方的 `/tmp/kvm-import` 全部改为可信真实目录下的新路径，见[安装权限要求](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/use/)。

```sh
(
  set -eu
  umask 077
  mkdir -m 700 /tmp/kvm-import
  cp /mnt/secure/tx.json /tmp/kvm-import/tx.json
  chmod 600 /tmp/kvm-import/tx.json
  sh /mnt/secure/install-pair.sh /tmp/kvm-import/tx.json
  rm /tmp/kvm-import/tx.json
  rmdir /tmp/kvm-import
)
```

两端安装器应分别提示 `Local profile installed. Wireless pairing has not been verified.`。T113i 应显示 `PAIRED`。安全卸载介质并收好。此时尚未验证两板能否互通。

## 6. 先启动接收，再发画面

本版由 T113i 建立带信标的私有 P2P 组，使用 WPA2-CCMP。仅在当地允许 5745、5765、5785、5805 MHz 主动发射和 80 MHz 频宽时使用。图传口不分配 IP，无需连接路由器。

**被控电脑**将画面送到连接 A133 的 HDMI 输出，选择对应 HDMI 音频设备。先播放带声音、能看出时间变化的内容。若用预览确认信号，开始图传前先退出该预览，释放拉流通道。

**T113i** 前台执行下方命令。看到 `Waiting for A133 on channel 161` 后保持终端打开，立即启动发送端。组网需在约 150 秒内完成。

```sh
kvm-display run
```

**A133** 在自己的终端中执行。两端程序都保留在前台。T113i 镜像已经带接收程序，无需再运行应用包中的 `rx/run.sh`。

```sh
cd /tmp/kvm-tx && sh run.sh
```

**看屏听音。** 在电脑上暂停、继续播放，确认 D320 画面和两只喇叭跟随变化。1080p60 是输入规格，屏幕为 1024×768，16∶9 画面显示为 1024×576。面板名义刷新率约 58.38 Hz，默认方案额外缓存 220 ms。

## 7. 在屏幕和终端确认连接

![顶部状态栏示例，接收流量 3.6 Mbps，A133 收到 −71 dBm，T113i 收到 −76 dBm](osd-preview.png)

图中是示例数值。`RX STREAM` 是 T113i 无线口的实际接收流量，含协议和补发开销。`A133` 是发送板收到的信号，`T113i` 是接收板收到的信号。dBm 越接近 0 越强，`--` 表示暂无有效读数。80 MHz 是信道宽度，顶部的 Mbps 会随内容变化。

有第二个独立终端时，在 **T113i** 运行下列命令。不要用两个程序同时打开同一个串口。只有一个终端时可以先看屏听音，退出后再看保留的本次日志。退出后的无线信息不代表连接时的频宽。

```sh
iw dev wlan0 info
kvm-display status
grep '^pair=confirmed ' /run/kvm-display/media.log
sleep 6
kvm-display status
```

| 看到什么 | 表示什么 |
| --- | --- |
| `PAIRED` | 本机有身份文件 |
| `listening role=RX mhz=5805` | T113i 正等发送板加入 |
| `connected role=RX mhz=5805` | 无线组已连接。再看 `iw` 是否报告信道 161、5805 MHz、宽度 80 MHz、中心频率 5775 MHz |
| `pair=confirmed frequency=5805 ip=0` | 本次媒体握手成功。默认 d81 模式约每 5 秒更新一次统计，比较两次 `video` 和 `audio` 是否递增 |

上次会话的日志可能还在。只有本次连接状态、递增的计数和实际画面声音一起符合，才能确认这次图传正常。

只有一个接收板终端时，先观察电脑和屏幕能否同步暂停、继续播放。按第 8 步正常退出后，在 **T113i** 查看最后两次统计。若本次组网未成功，旧日志不能用来判断本次握手。

```sh
grep '^pair=confirmed ' /run/kvm-display/media.log
grep '^t=' /run/kvm-display/media.log | tail -n 2
grep '^DSAV ' /run/kvm-display/pcm.log | tail -n 2
```

## 8. 停止、再次启动与排查

在两端运行程序的前台终端分别按 **Ctrl+C**，等待清理完成并回到提示符。若还有 `session.lock` 或 `group.pid`，先确认任务状态，不要直接删锁。单次拉流最长 3,600 秒。断开或到时后，确认原会话已退出，再按第 6 步启动。重启后先确认两端身份仍在、A133 程序已备好。原身份有效时无需重新输入确认码。

| 现象 | 先看哪里 | 下一步 |
| --- | --- | --- |
| `Receiver not paired` 或 `UNPAIRED` | T113i 的 `kvm-display status` | 用同一批的 `rx.json` 完成导入。若曾登记过，先找离线备份 |
| `Group setup failed.` 或长时间没有连接 | T113i 的 `kvm-display status` 和 A133 的 `/tmp/kvm-tx/group.status` | 查 `error phase=`。先检查专用接口、原无线服务占用和驱动允许的信道。`group_add` 失败时核对四个子信道，不绕过地区限制 |
| 已连接，但报 `pair timeout` | 核对两块板的角色、稳定 MAC 和原始登记批次 | 确认两端均为本版默认模式。不要单边重建身份 |
| 已握手却没有画面 | A133 上执行 `tail -n 5 /tmp/kvm-tx/feed.log` | `already in use` 表示媒体通道被占，`local session unavailable` 时按[发送端检查](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/use/)核对本机服务和配置权限 |
| 画面停顿或声音断续 | 两次 `kvm-display status` 中的 `packet_loss`、`drop_v`、`pcm_xruns` 增量 | 先固定动态片源并缩短距离复测。若只有声音异常，退出后再跑第 3 步，区分本地播放问题和无线丢包 |

若需反馈，请只提供型号、版本、失败步骤和脱敏后的计数。保留身份文件、服务配置和原始日志在本机。继续开发见[应用源码与 SDK 重建](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/development/)。
