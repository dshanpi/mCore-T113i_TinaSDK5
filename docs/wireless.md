# TEST PLUS 无线链路实验

本板用 AIC8800D80 的 SDIO Wi-Fi 和 UART1 蓝牙。USB 只用于开发调试。无线 CarPlay 通常先经蓝牙建立 iAP2 控制连接，交换网络配置，再经 Wi-Fi 建立媒体会话。仅关联热点不能触发 CarPlay。

## iPhone 发现与配对

Qt 启动后自动运行 `t113-discover`，通过 BlueZ D-Bus 在 5 分钟内发布经典蓝牙 iAP 和 CarPlay 服务，启用 SSP 数字比较。iPhone 打开「设置 → 通用 → CarPlay 车载」，在可用车辆中选择 T113i-Drive。核对两端六位配对码，一致时用板端键盘回车、鼠标或串口 `m238-control ok` 确认。超时后可重新进入 CarPlay 页面。此步骤无需手动接入热点。

实测 iPhone 列出了 T113i-Drive，BlueZ 保存了配对记录。发现程序只负责广播和数值比较，未处理入站 iAP2 会话。仅在板上只有一台已配对测试设备时，可另行运行下文构建的 `iap-check`。它通过该手机的 RFCOMM 主动建立诊断连接，遇到证书请求直接退出，不发送空证书。此次实机记录如下。

```text
Paired: yes
RFCOMM connected (iAP2 link handshake starting)
iAP2 rx=0xaa00 certificate requested
Trigger failed: MFi identity required
```

最后一行来自本地程序，退出码为 3。手机发出了请求，尚未验证认证成功后的网络交接和视频接收。ESP32-S3 参考项目的[说明](https://github.com/xmz28/Carplay-S3)明确区分有线完整固件和不含认证身份的源码。

## 独立验证顺序

1. 串口执行 `t113-hotspot start`。新建 WPA2 测试热点，默认信道 36，口令随机生成，由板端 root 读取 /run/t113-wireless/ap.conf 查看。已连接其他无线网络时脚本会退出。热点只提供本地 DHCP，不转发互联网。执行 `t113-hotspot status` 和 `hostapd_cli -p /run/t113-wireless/ctrl all_sta` 查看关联和信号。结束后用 `t113-hotspot stop`。
2. 手动运行下方构建的 `linktest`，手机加入该热点后用浏览器访问 `http://192.168.53.1/`。服务仅监听该 IPv4 地址，10 分钟退出。上下行各 8 MiB 合成数据，浏览器以端到端时间计算速率，逐字节校验。应用结果与 Wi-Fi 协商速率分开记录。
3. `m3_test` 用本地样例检查加密、配对、视频包转换和音频包排序。此项不需要手机。
4. 在隔离的开发网络手动执行 `t113-wireless --bench`。它使用 /run 下的临时身份、上游测试 PIN、简化 IPv4 mDNS 公告和 RTSP 7000 端口。只用于开发，勿在公共网络运行。测试程序未加入默认自启，未写入量产镜像。用另一终端执行下方模拟发送命令。
5. 仅当具备已授权的配件身份及配对过的设备时，才可验证 `t113-wireless --paired BT_ADDRESS`。该入口需要受限目录 `/etc/t113-mfi`，缺文件会拒绝启动。禁止将配件私钥、配对数据或热点口令提交到 Git。未提供真实配件身份，本次没有验证这条路径。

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

- 同板运行发送端和接收端时，目标地址虽为 wlan0 地址，流量走本机路由。接收端使用 AWStreamPlayer，测试中提交 120 个访问单元，日志中计得 118 次 SHW。无法据此保证每帧上屏。模拟 HID 的按下和松开已在对端收到。没有接通真实手机音频、通话、Siri 或鼠标操作映射。
- 实机 5 GHz 首轮同时扫描蓝牙时，手机 50 个 1400 字节 ICMP 包全部应答。后续信号下降时出现连续超时，首轮结果不足以证明可持续传送投屏视频。后续两轮 150 包分别只收到 0 和 15 个应答，最弱观测信号 −83 dBm。手机浏览器测速没有完成。
- [启明云端的 ESP32-P4X 参考](https://github.com/Wireless-TAG-Maker/ESP-CarPlay/blob/main/README.zh-CN.md) 展示的是 USB 有线模式。其默认 UI、自检和真实手机认证分属不同构建模式。
