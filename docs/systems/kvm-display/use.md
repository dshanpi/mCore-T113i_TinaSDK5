# 配对与接收 A133 音视频

本页适用于 **A133 DsKVM 发送端和 T113i D320 KVM Display R2 接收端**。第一次配置需要一台可信 Linux 电脑，能分别进入两块板的本地 root Shell，并有私密的文件传递方式。首次拷贝文件可见[上手教程第 5 步](first-run.md)。已有同一对板的有效身份时，保留现有文件，直接从第 3 步开始。

## 1. 两端分别核对

两板各自运行以下命令。使用 `wlan0` 的稳定单播 MAC 地址，勿填 P2P 发现地址。A133 为 TX，T113i 为 RX，两者必须不同。重启会改变地址、没有 `wlan0`、已有 IP 地址或桥接时，先停止配对并检查系统。

```sh
cat /sys/class/net/wlan0/address
ip addr show dev wlan0
iw dev wlan0 info
```

图传口应专用并禁用 DHCP 和 IPv6。维护 A133 时保留有线通道。仅在当地允许 5745、5765、5785、5805 MHz 主动发射及 80 MHz 信道时启用图传。

### A133 服务和权限

先确认 **A133** 的 [DsKVM](https://github.com/dshanpi/DsKVM) 系统已有 HDMI 输入，再用本机 root 终端检查工具和文件权限。以下命令仅列出配置路径的属性。

```sh
command -v wpa_cli
test -x /usr/lib/dskvm-presence/presence-wpa && echo "presence-wpa OK"
ls -ld /overlay/aitvbox/ipkvm /overlay/aitvbox/ipkvm/config.json
```

目录权限应为 0700（`drwx------`），`config.json` 为 0600（`-rw-------`）的普通文件，大小不超过 2 MiB。两者均不能是符号链接。配置由 DsKVM 服务维护，需含有效的本机会话字段 `local_auth_token`。不要打印、外传或手工替换此文件。若配置缺失或权限不符，请先核对 A133 的系统版本和服务状态。

发送程序 [livefeed](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/8d501c77ab2149317395e106164f34a0fc9a6c86/apps/src/dslink/cmd/livefeed/main.go) 仅访问 **A133 本机** 的 `http://127.0.0.1:80`，不使用代理或重定向。以下接口均需由该服务直接返回 HTTP 200。程序会自动完成检查和授权，无需手工发送请求。

| 请求 | 兼容性要求 |
|---|---|
| `GET /api/replay/status` | 回放和保存状态 `Active`、`Saving` 均为 false |
| `GET /api/media/status` | `Record.Active`、`Record.Stopping`、`Stream.Active`、`Stream.Waiting`、`Stream.Push.Active` 均为 false |
| `POST /api/media/grant` | 支持带音频的拉流授权并返回有效的 `Token` |
| `GET /api/media/live.mp4` | 支持按次授权拉流，响应类型为 `video/mp4`，内容为兼容 DsKVM 的分片 MP4，画面用 H.264，声音用 48 kHz 双声道 Opus |

状态字段缺失时程序会拒绝拉流。已有录制、回放、保存、推流或其他拉流时，等待原任务结束再测试。无线口只传二层数据，不需要给两端配置 IP。

## 2. 首次配对

在可信 **Linux 电脑** 上进入[已校验的应用包](downloads.md)所在目录。以下命令以 root 执行，目标目录 `/root/kvm-pair` 必须全新并位于 Git 仓库外。按提示填写各端地址，再按工具提示两次输入相同的七位离线确认码。

```sh
umask 077
tar xzf DsKVM_Direct80_R2_Apps.tar.gz
cd DsKVM_Direct80_R2_Apps
read -r -p "A133 wlan0 MAC: " TX_MAC
read -r -p "T113i wlan0 MAC: " RX_MAC
python3 -B tools/rawpair.py /root/kvm-pair "$TX_MAC" "$RX_MAC"
```

工具生成 `tx.json` 和 `rx.json`。离线码只用于这次核对。无线连接仍需后面的实际建链。通过可信介质或独立维护通道把 **tx.json 只交给 A133，rx.json 只交给 T113i**。不要把配置内容或终端记录贴到工单、仓库和公开附件中。

先复制到板内的私有临时目录。下例用 `/mnt/secure` 代表**已确认的实际挂载点**，按现场路径替换。若无法确认介质已挂载或文件来源可信，请先停下。不要直接在 FAT 介质上设置 Linux 权限。

在 **T113i** 运行以下命令。若导入目录或已有身份导致拒绝，先核对原有配对，不覆盖旧文件。

```sh
(
  set -eu
  umask 077
  mkdir -m 700 /run/kvm-import
  cp /mnt/secure/rx.json /run/kvm-import/rx.json
  chmod 600 /run/kvm-import/rx.json
  kvm-display pair /run/kvm-import/rx.json
  rm -f /run/kvm-import/rx.json
  rmdir /run/kvm-import
)
```

在 **A133** 上先把应用包的 `tools` 目录通过维护通道复制到新建的 root 专有目录 `/tmp/kvm-tools`，确保其中有 `install-pair.sh`，再执行以下命令。

```sh
(
  set -eu
  umask 077
  mkdir -m 700 /run/kvm-import
  cp /mnt/secure/tx.json /run/kvm-import/tx.json
  chmod 600 /run/kvm-import/tx.json
  sh /tmp/kvm-tools/install-pair.sh /run/kvm-import/tx.json
  rm -f /run/kvm-import/tx.json
  rmdir /run/kvm-import
)
```

安装目标为本端 `/etc/dskvm-raw-lab/link.json`。源文件必须通过绝对路径传入，父目录为 root 所有、权限 0700，文件为 root 所有、权限 0600，均使用真实路径，文件不允许硬链接。若中途失败，私有导入目录可能仍在，核对后谨慎清理本次导入的副本，并离线保管原件。

## 3. 先接收再发送

先把解压后的 `tx` 目录内容放到 **A133** 新建的 root 专有目录 `/tmp/kvm-tx` 下，确认该目录直接包含 `run.sh`。本机 R2 镜像内已带接收程序，不用重复启动应用包的 `rx` 副本。

在 **T113i** 前台运行以下命令。

```sh
kvm-display run
```

随后立即在 **A133** 启动发送程序。组网需在约 **150 秒内**完成。

```sh
cd /tmp/kvm-tx && chmod 700 . ./* && sh run.sh
```

两端保持进程运行。T113i 建立带信标的私有 P2P 组，A133 作为预配置客户端加入。图传使用 `0x88B5`，状态查询使用 `0x88B6`。若 A133 原有配套发现服务在运行，脚本会尝试临时接管，退出时恢复。

在 **T113i 另一终端** 确认连接和媒体握手。

```sh
iw dev wlan0 info
kvm-display status
grep '^pair=confirmed ' /run/kvm-display/media.log
```

应看到信道 161、宽度 80 MHz、中心频率 5775 MHz。状态中的 `PAIRED` 只表示本机已有身份文件。查看本次日志是否出现 `pair=confirmed`，重复查看状态时 `video` 和 `audio` 应递增。

**单次拉流上限为 3,600 秒。** 掉线、到时或需要结束测试时，在两端仍运行的前台终端分别按 Ctrl+C。等待清理完成，再按先接收后发送的顺序启动。临时目录中的应用可能随重启消失，重启后重新核对路径。

需要对比原 24＋8 前向纠错模式时，结束默认 d81 会话，T113i 改用 `kvm-display run fec`，A133 在发送目录改用 `sh run.sh fec`，两端须使用同一模式。

## 4. 看懂顶部状态栏

![D320 顶栏示例，接收流量和两端信号强度均为演示值](../../public/images/kvm-osd-r2.png)

| 字段 | 读法 |
|---|---|
| RX STREAM | T113i 无线口每秒接收的流量，含协议头、补发或纠错数据及状态通信。单位为 Mbps 或 kbps |
| A133 | 发送板 A133 测到的 T113i 组主信号强度 |
| T113i | 接收板 T113i 测到的 A133 信号强度 |

信号值单位为 dBm，越接近 0 越强。缺少新数据时显示双横线。看到数字后再确认画面随电脑操作变化、左右扬声器能听到音源。速率增长本身无法证明视频已显示。

## 5. 按现象排查

- **配对超时**。从独立维护终端查看两块板的 `iw dev wlan0 info`。预期为信道 161、5805 MHz、宽度 80 MHz、中心 5775 MHz。核对本端角色、对端 MAC 和允许的频段。不要自由更改区域限制。
- **有信号，没有画面**。检查 A133 HDMI 输入、拉流占用情况、发送目录下的 `feed.log` 和 T113i 的 `kvm-display status`。若本地演示也失败，回到[本地自检](quickstart.md)。
- **画面卡住或声音断续**。先记录发生时的两端信号和接收速率，检查 `packet_loss`、`drop_v`、`pcm_xruns` 的增量，缩短距离并移除遮挡后复测。参照[验证记录](validation.md)区分无线缺片、显示停顿和声卡欠载。
