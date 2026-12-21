# DsKVM Direct80 R2 应用

适用于已经配有 AIC8800D80 的 A133 DsKVM 和 T113i D320 KVM Display R2。独立应用包包含两个架构的程序和配对工具。接收镜像已经内置 rx 程序。发送侧要求板上已有支持本机 /api/media/live.mp4 拉流的 DsKVM 服务、/usr/lib/dskvm-presence/presence-wpa 和 wpa_cli。缺少任一项时先向发送端维护者确认配套版本，不会自动覆盖发送板系统。

## 安全登记

用双方可信串口各自运行 `cat /sys/class/net/wlan0/address`，确认两块模组的稳定单播地址。不要使用 P2P 发现地址。使用可信 Linux 电脑的 root 终端，在解压后的应用目录操作，目标必须是全新的非 Git 目录。

```sh
umask 077
read -r -p 'A133 wlan0 MAC ' TX_MAC
read -r -p 'T113i wlan0 MAC ' RX_MAC
python3 -B tools/rawpair.py /root/kvm-pair "$TX_MAC" "$RX_MAC"
```

两次输入相同的七位一次性确认码。工具另用系统随机源生成这对设备的长期凭据。不要发送、打印或提交生成的文件。分别通过受信任的维护通道传输 tx.json 给 A133、rx.json 给 T113i。每块板均用新建的 /run/kvm-import 目录，root 属主、权限 0700，文件为 root 属主、单链接常规文件、0600。不要通过公开服务或图传接口传送。

在 T113i 运行 `kvm-display pair /run/kvm-import/rx.json`。在 A133 运行 `sh tools/install-pair.sh /run/kvm-import/tx.json`。安装器只在本机没有旧配对时写入 /etc/dskvm-raw-lab/link.json。原有兼容配对可直接使用。拒绝覆盖时先核实原设备身份，不能盲删。成功后移除受控传输用的临时副本，安全保管离线备份。

## 启动

仅在当地允许 5745、5765、5785、5805 MHz 主动发射及 80 MHz 使用时启用。两端 wlan0 均应专用、无地址、无网桥，禁用 DHCP 与 IPv6。A133 保持有线管理，已有录像、回放、推流或拉流会阻止启动。T113i 组主会发送信标。

1. 在接收板执行 `kvm-display run`。若只复测接收应用，可将 rx 目录内容放入新的 /tmp/kvm-rx，进入该目录执行 `chmod 700 . ./* && sh run.sh`。两种启动方式只能用一种。
2. 将 tx 目录内容放入发送板上新建的 /tmp/kvm-tx。150 秒内在 A133 执行 `cd /tmp/kvm-tx && chmod 700 . ./* && sh run.sh`。如原有专用发现服务在运行，组脚本尝试接管并在退出时恢复。
3. 检查两端 `iw dev wlan0 info` 是否为 161、80 MHz、中心 5775 MHz。接收板另一控制台查看 `kvm-display status`，media.log 应有 pair=confirmed，video 和 audio 递增。图传使用 0x88B5，信号状态查询使用 0x88B6，均仅对已登记设备开放。射频速率会自动变化。
4. 顶部 RX STREAM 按 wlan0 接收字节增量计算，包含补发和协议开销。A133 和 T113i 分别显示本端收到对端的信号强度。状态超时显示双横线。频繁缺片时先核实两端天线、距离和遮挡，检查 packet_loss、drop_v、pcm_xruns。
5. 本版单次拉流上限 3600 秒。按 Ctrl+C 退出，等两个会话都完成清理后再启动。掉线或到时需要重新运行。双方同时改用 `kvm-display run fec` 与 `sh run.sh fec` 可试用原 24＋8 纠错链路。不能与默认 d81 模式混用。

[手册与硬件限制](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/kvm-display/)
