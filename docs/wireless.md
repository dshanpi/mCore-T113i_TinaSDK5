# TEST PLUS 无线链路实验

本板用 AIC8800D80 的 SDIO Wi-Fi 和 UART1 蓝牙。USB 只用于开发调试。无线 CarPlay 通常先经蓝牙建立 iAP2 控制连接，交换网络配置，再经 Wi-Fi 建立媒体会话。仅关联热点不能触发 CarPlay。

## 当前实机结果

2026-12-14：已完成真实 iPhone 无线 CarPlay 的配对、MFi 认证、5 GHz 自动入网、媒体会话和 1920×1080 硬解码显示。用户已确认 HDMI 上出现 CarPlay 画面。手机主动连接和板端主动重连都已建立过真实视频会话。重复 H.264 配置导致的解码器重建已修复，用户已确认画面稳定、不再闪烁。模拟触摸已完成真实手机点击和双向滑动验证；底板功放音乐已验证连续播放；Siri 音频及实体鼠标映射尚未完成联调。

下面的发现流程与早期实验记录保留用于定位阶段边界。

## iPhone 发现与配对

Qt 启动后自动运行 `t113-discover`，通过 BlueZ D-Bus 在 5 分钟内发布经典蓝牙 iAP 和 CarPlay 服务，启用 SSP 数字比较。iPhone 打开「设置 → 通用 → CarPlay 车载」，在可用车辆中选择 T113i-Drive。核对两端六位配对码，一致时用板端键盘回车、鼠标或串口 `m238-control ok` 确认。此步骤无需手动接入热点。

R5 已知限制：窗口超时后发现进程仍驻留，`m238-control carplay` 只切页，不能保证重新开放发现。确认没有正在播放或连接的手机会话后，可执行 `/etc/init.d/S99m238lvds restart` 重启 Qt 和其发现子进程，再查看新发现窗口。该动作会暂时中断界面和蓝牙服务；这是按进程代码给出的恢复方法，本轮未在实板执行验证，不要在音乐播放中使用。

实测 iPhone 列出了 T113i-Drive，BlueZ 保存了配对记录。早期版本的发现程序只负责广播和数值比较，未处理入站 iAP2 会话；当前版本已通过 BlueZ 文件描述符交接到接收程序。仅在板上只有一台已配对测试设备时，可另行运行下文构建的 `iap-check`。它通过该手机的 RFCOMM 主动建立诊断连接，遇到证书请求直接退出，不发送空证书。此次实机记录如下。

```text
Paired: yes
RFCOMM connected (iAP2 link handshake starting)
iAP2 rx=0xaa00 certificate requested
Trigger failed: MFi identity required
```

最后一行来自本地程序，退出码为 3。这是早期诊断结果；后续真实认证、网络交接和视频接收结果见本文下方实机记录。ESP32-S3 参考项目的[说明](https://github.com/xmz28/Carplay-S3)明确区分有线完整固件和不含认证身份的源码。

## 独立验证顺序

1. 串口执行 `t113-hotspot start`。新建 WPA2 测试热点，默认信道 36，口令随机生成，由板端 root 读取 /run/t113-wireless/ap.conf 查看。已连接其他无线网络时脚本会退出。热点只提供本地 DHCP，不转发互联网。执行 `t113-hotspot status` 和 `hostapd_cli -p /run/t113-wireless/ctrl all_sta` 查看关联和信号。结束后用 `t113-hotspot stop`。
2. 手动运行下方构建的 `linktest`，手机加入该热点后用浏览器访问 `http://192.168.53.1/`。服务仅监听该 IPv4 地址，10 分钟退出。上下行各 8 MiB 合成数据，浏览器以端到端时间计算速率，逐字节校验。应用结果与 Wi-Fi 协商速率分开记录。
3. `m3_test` 用本地样例检查加密、配对、视频包转换和音频包排序。此项不需要手机。
4. 在隔离的开发网络手动执行 `t113-wireless --bench`。它使用 /run 下的临时身份、上游测试 PIN、简化 IPv4 mDNS 公告和 RTSP 7000 端口。只用于开发，勿在公共网络运行。测试程序未加入默认自启，未写入量产镜像。用另一终端执行下方模拟发送命令。
5. 仅当具备已授权的配件身份及配对过的设备时，才可验证 `t113-wireless --paired BT_ADDRESS`。该入口需要受限目录 `/etc/t113-mfi`，缺文件会拒绝启动。禁止将配件私钥、配对数据或热点口令提交到 Git。当前已使用用户提供的产品身份验证真实手机连接；身份材料不随公开源码分发。

## 构建

Linux ARMv7 开发程序对接 [AllPlay](https://github.com/UnmetDecade/AllPlay/tree/9086b0d52c22e3cde3ff8e80872d9fba4590fb71) 的 GPL‑3.0 协议实现，独立构建。仓库仅包含适配代码。使用协议源码的许可条件及第三方声明见上游 LICENSE 与 THIRD_PARTY_NOTICES.md。分发链接了芯片厂商媒体库的程序前，需核查相应许可兼容性。

```sh
# 在本仓库根目录，SDK 指向已构建的 Tina SDK。
export HOST_DIR="$SDK/out/t113_i/dshanpi_mcorew/buildroot/buildroot/host"
app=overlay/buildroot/buildroot-201902/board/m238hvn03-lvds
work=$(mktemp -d)
git clone https://github.com/UnmetDecade/AllPlay.git "$work/src"
git -C "$work/src" checkout --detach 9086b0d52c22e3cde3ff8e80872d9fba4590fb71
bash "$app/wireless/build.sh" "$work/src" "$work/out"
ffmpeg -f lavfi -i testsrc2=size=1920x1080:rate=30 -frames:v 120 \
  -c:v libx264 -preset ultrafast -tune zerolatency -b:v 5M \
  -x264-params keyint=30:scenecut=0:threads=1:aud=1 -f h264 "$work/out/drive-test.h264"
```

音频构建还需要 SDK staging 中的 FAAD2 和 Opus 开发文件（`neaacdec.h`、`opus/opus.h`、`libfaad.so`、`libopus.so`）。`build.sh` 会将运行库复制到 `out/runtime-lib`；安装接收程序时，应同时把其中的 `libfaad.so.2`、`libopus.so.0` 安装到目标 `/usr/lib`。临时运行可以使用 `LD_LIBRARY_PATH="$work/out/runtime-lib"`，板端应替换为实际上传目录。

将输出目录中的测试程序和码流放入板上 /tmp。板上测试命令如下，结束后用 SIGTERM 关闭接收端，释放视频图层。

```sh
cd /tmp
./m3_test
./t113-wireless --bench >/tmp/receiver.log 2>&1 &
rx=$!
sleep 2
./test_sender --host 192.168.53.1 --h264 drive-test.h264 --fps 30 --frames 120 &
tx=$!
sleep 2
echo '720 540 1' >/run/t113-wireless/input
echo '720 540 0' >/run/t113-wireless/input
cat /sys/class/disp/disp/attr/sys
wait "$tx"
kill -TERM "$rx"
wait "$rx"
```

## 已知边界

- 同板运行发送端和接收端时，目标地址虽为 wlan0 地址，流量走本机路由。接收端使用 AWStreamPlayer，测试中提交 120 个访问单元，日志中计得 118 次 SHW。无法据此保证每帧上屏。模拟 HID 的按下和松开已在对端收到。此项是早期模拟测试；后续真实手机音乐已接通，通话、Siri 和实体鼠标映射仍未验收。
- 实机 5 GHz 首轮同时扫描蓝牙时，手机 50 个 1400 字节 ICMP 包全部应答。后续信号下降时出现连续超时，首轮结果不足以证明可持续传送投屏视频。后续两轮 150 包分别只收到 0 和 15 个应答，最弱观测信号 −83 dBm。手机浏览器测速没有完成。
- [启明云端的 ESP32-P4X 参考](https://github.com/Wireless-TAG-Maker/ESP-CarPlay/blob/main/README.zh-CN.md) 展示的是 USB 有线模式。其默认 UI、自检和真实手机认证分属不同构建模式。

## 2026-12-14 实机认证与画面联调

用户确认 V821 产品及认证材料归属，并授权本地接入测试。身份文件保存在板上 `/etc/t113-mfi`（目录 0700、文件 0600），不包含在源码、补丁或公开镜像内。

实机多轮收到 `0xAA00`、32 字节 `0xAA02` 和 `0xAA05 authentication passed`，随后收到 `0x1D02 identification accepted`、`0x5702`、`0x4E0D available=1`。初期停在无线接续阶段。补齐入站接收和进程持续运行、重新配对后，手机自动关联 5 GHz 热点，建立 TCP/7000 会话，H.264 1920×1080 画面已送入 DE 视频图层，用户确认 HDMI 显示。

本轮适配：

- 把 hostapd 实际信道传到 iAP2 Wi-Fi 配置，并提供 wlan0 的 BSSID。
- Qt 通过接收端状态文件及存活 PID 显示实际连接阶段，配对码优先显示。
- 配对确认窗口从 24 秒延长至 120 秒；仅在数字比较得到用户确认后设置设备 Trusted。
- BlueZ `NewConnection` 将已认证的 RFCOMM 文件描述符交给 `t113-wireless --incoming-fd`，补齐手机主动连接入口。该入口已在实机完成配对后的自动连接和视频显示。

曾临时测试在 `0x4E0D available=1` 时提前发送 `0x4301`，仍无 Wi-Fi 关联；此实验已移除，当前按手机的 `0x4300` 请求启动。热点改名对照未单独解决问题。不要将认证成功或发送启动请求标记成投屏成功。

### 显示稳定性与进程生命周期

- `S99m238lvds` 使用 nohup 启动 Qt，修复 ADB 调试会话结束后界面和发现子进程退出的问题。
- 发现窗口结束时仅关闭 discoverable/pairable，保留服务注册和已配对设备连接，避免 5 分钟后断流。
- 手机反复发送相同 AVC 配置时，接收端保留原解码器与视频图层；仅在 SPS/PPS 或尺寸变化时重建。修复后首轮实机观察中配置生效次数为 1，视频访问单元持续增加。
- 解析 `0x4300` 的无线可用字段；手机报告不可用时，停止发起会话并在界面显示实际状态。
- 蓝牙主动与被动连接统一使用 T113i / Dshan 设备信息。
- 临时关闭了控制器 SNIFF 链路策略以排查 LMP 超时；尚未证明它是原始连接问题的根因，未写入开机配置。

上述联调阶段仅增量更新实板程序，没有重新打包或烧写 R4 镜像。随后制作了独立的 [R5-TEST 镜像](test-firmware-r5.md)，已经包含这些改动，但尚未重刷验收。不要把旧 R4 镜像当作包含本轮 CarPlay 改动的版本。

现场复测结论：用户确认“已经稳定，不闪了”。修复后的接收日志显示解码器配置生效次数保持 1，视频访问单元持续增加至至少 180；这是功能验证，不代表已经完成长时间稳定性或零丢帧测试。

### 真实手机触摸回传验证

2026-12-14：通过 `/run/t113-wireless/input` 写入 `x y down`（1920×1080 坐标、down 为 1/0），实测打开设置、返回应用桌面、向左切页、向右回到原页。每一步用显示控制器 capture_dump 截图确认实际画面变化。HDMI 屏无触摸硬件，此测试使用接收端经 CarPlay 事件通道发送模拟触摸；没有更改手机设置。截图只保存在本地 output，不提交用户手机画面到公开仓库。

### TEST PLUS 底板功放音频（2026-12-14）

真实 iPhone 网易云音乐已验证通过无线 CarPlay 输出到板载喇叭，用户确认声音连续正常。输出路径为 AAC-LC 48 kHz 双声道 → FAAD2 → ALSA `hw:0,0` → T113 差分 LINEOUT → U1/U16 AW8010AFCR → J4/J5。此路径不是 LT9611 HDMI 音频。

`S47testplus-audio` 设置左右 LINEOUT 为 `differ`，打开 LINEOUTL/LINEOUTR/SPK，使用 LINEOUT 音量 20。原理图上的功放 SHUTDOWN# 由 3.3 V 电阻上拉使能，无需添加 CPU PA GPIO；保持设备树 `pa-pin-max = <0>`。

原接收程序未设置 `ReceiverConfig::audio`，手机音频流没有落到声卡。新增 `wireless/audio-output.h` 后，AAC 解码和 ALSA 写入由独立线程完成，网络接收线程仅写入有界队列。实测手机约每 384 ms 成批发送 18 个 AAC 包，最初 100 ms 声卡缓冲出现欠载；现使用约 512 ms AAC 起播预缓冲、200 ms ALSA 缓冲，并保留短 AAC 静音帧。连续 4500 个 AAC 帧的采样记录中，解码错误、ALSA 欠载、应用队列丢弃均为 0，用户确认卡顿消失。这是本次观测窗口，不代表所有网络条件均无丢包。

当前音频接口只有一个输出实例；尚未实现音乐与提示音的多流混音、麦克风回传及基于 RTP 时间戳的音画同步。LPCM/Opus 路径已编译，但没有完成对应真实手机场景验证。此次修复已写入实板文件系统，随后也已打入 R5-TEST 整机镜像；该新镜像尚未重新烧录和冷启动验收。

现场后续换喇叭复核，用户确认存在喇叭问题；此结论与前面已通过计数定位并修复的软件欠载问题分别记录。
