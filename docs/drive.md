# Dshan Drive R9 使用说明

> 本文保留旧 LVDS/迁移阶段记录。当前 TEST PLUS HDMI、真实无线 CarPlay 和功放音频状态以 [系统 README](../README.md) 与 [无线文档](wireless.md) 为准。

适配 2026-12-07 底板、T113-i 核心板、512 MiB SPI NAND、M238HVN03.3 双路 LVDS 和实测的外置背光板。镜像用全志 Dragon 从已点亮的 R6 重新封装，启动包、内核、设备树和分区表均沿用 R6。只替换 UBIFS 和对应校验项，设备树里的 firmware-id 仍显示 R6。请以界面右上角的「系统信息」和 /usr/bin/m238-drive 判断 R9 版本。

## 1080p30 与 720p30

默认向 AutoKit 接收盒和 CarLife v1 手机请求 1920×1080、30 fps，LVDS 面板保持原来的 1920×1080、约 60 Hz。首页标注的是请求档位，手机或接收盒仍可能返回较低的分辨率。

在开始连接前打开右上角「系统信息」，选择 1080p30 或 720p30，返回首页后重新连接。键盘左右键可选择。无触摸时先执行 `m238-control home`，再执行 `m238-control 1080p` 或 `m238-control 720p`。切换仅在当前界面进程内生效，重启恢复 1080p30。直接运行板端接收程序时，默认使用 1080p30，可在模式参数后附加 `--720p`，例如 `m238-projection --relay --720p`。

本地回放使用随包新版脚本，默认读取板端请求。已经刷过 R8 时也可以不重刷，按下方步骤开启 ADB、进入「等待电脑转发」，用新版脚本明确指定回放尺寸。

```powershell
python projection_bridge.py --replay "D:\demo.mp4" --resolution 1080p --seconds 4
```

该选项只覆盖本地回放或临时部署的接收端，不能改变旧版内置程序向真实盒子发送的请求。需要默认 1080p 和屏内切换功能时请用 R9 镜像。

验证使用 1080p60 原片分别转成两档 30 fps H.264，经过 QEMU 上的 ARM 接收程序测试版拆包后，用 FFmpeg 对发送和接收的码流解码。每档 4 秒、120 帧的 MD5 逐帧一致，PCM 各 768000 字节完全相同。裸 H.264 的 ffprobe r_frame_rate 显示 60/1，逐行固定帧率的 SPS 参数为 time_scale=60、num_units_in_tick=1，帧率为 60 ÷ 2 ÷ 1 = 30 fps。实际发送节奏约为 30 fps。此测试不覆盖 T113 硬解、LVDS 实际呈现或手机链路。

## 烧录和启动

使用原来成功烧录 R6 的全志 USB FEL 烧录工具，载入 T113i-M238-Drive-R9-NAND512.img。它是整机镜像，写入前先备份需保留的 NAND 数据。只选择这块板，确认供电稳定后再开始。U16 接电脑，按住 K1，短按并松开 K2，再松开 K1 进入 FEL。烧录完成后从板载 NAND 启动。这里没有使用 TF 卡裸写格式。

系统通过 S99m238lvds 自动启动全屏 Qt 5.11.3 车机主页。主界面显示北京时间，若系统年份早于 2026 年则显示等待校时。接收盒状态和网络信息以板端检测结果为准，PC 上的接收盒不会被板端当成本地设备。附带的预览采用固定示例时间和 IP，使用 ARM 程序在 QEMU 加载 R6 系统库离屏生成。尚未完成这版镜像的实体板启动、触摸和手机端到端验证。

## 无触摸屏时操作

接 DEBUG1 串口，UART3，115200 8N1，模块电源脚留空。以下命令在板端执行。若使用可信调试电脑，接好 U16 后可先从串口执行 `m238-adb`，然后在 PC 上运行 `adb -s T113M238 shell`。固件不默认开启 ADB。

```sh
m238-control info
m238-control home
m238-control carplay
m238-control ok
m238-control back
```

每条命令独立生效。还支持 auto、carlife、iccoa、left、right。返回首页时会停止当前由界面启动的接收进程。外接键盘可用左右、回车、Esc。如有真实触摸屏可点击操作。需向投屏会话转发触摸时，在板端指定实际 evdev 设备后重启界面，例如 `M238_TOUCH=/dev/input/event2 /etc/init.d/S99m238lvds restart`。未接入时不要指定该变量。

## 接收盒或本地视频

现版底板 U16 是 USB Device。将兼容 AutoKit 的接收盒接到电脑，使用原板 U16 + ADB 转发。实际支持的协议取决于盒子固件。普通原车有线转无线盒不一定适用。此方案不含手机直连 CarPlay 或 Android Auto 协议栈。

1. 板端执行 `m238-adb`。在界面选择 CarPlay 或 Android Auto 并按「等待电脑转发」。无触摸时依次执行 `m238-control carplay` 或 `m238-control auto`，然后 `m238-control ok`。
2. PC 安装 Python、ADB，在随包 projection_bridge.py 所在目录运行以下命令。R9 已内置接收端，因此无需 --deploy。

```powershell
python -m pip install pyusb libusb-package
python projection_bridge.py --keys
```

Windows 需要支持 libusb 的盒子驱动。盒子应有接口 0 和双向 bulk，VID/PID 为 1314:1520 或 1314:1521。按盒子说明完成手机配对。PC 控制键为 WASD、回车、退格、H 和空格。切换手机协议由盒子负责，两个入口共用同一个接收进程。

没有接收盒也能试视频。在上面第 1 步后，电脑装好含 libx264 的 FFmpeg，使用带音轨的 MP4，运行 `python projection_bridge.py --replay "D:\demo.mp4" --seconds 8`。本地视频结束后连接自动关闭。每次重连前重新进入等待状态。

## CarLife v1

板子和手机需已接入同一可信局域网。本界面不配置 Wi-Fi。手机必须支持旧版六通道服务。输入手机 IPv4 后按「连接手机」，也可在板端依次执行以下命令，替换示例地址。

```sh
m238-control carlife
m238-control ip 192.168.1.50
m238-control ok
```

新版 CarLife+ 及需要厂商认证的服务尚未验证。ICCOA Carlink 页面只显示未接入说明。

## 排查和恢复

```sh
cat /run/m238-drive/drive.log
pidof m238-drive
/etc/init.d/S99m238lvds stop
m238-lvds-test normal
m238-fb-bars --rgb
/etc/init.d/S99m238lvds start
```

上面最后四行用于退出界面、重现 R6 色条并重新启动。若要保持原三色条自启，可重新刷回原 R6 镜像。当前版本适合台架测试。

## 编译和记录

源码相对仓库路径为 `overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/cockpit/drive.cpp`。板级 post-build.sh 编译程序、安装背景及字体，rootfs-overlay 提供启动脚本及命令。Qt 依赖 Core、Gui、Widgets、Network 和 linuxfb 插件。使用 Noto Sans SC 的字形子集，授权文本在固件 /usr/share/m238-drive/OFL.txt。背景由内置 imagegen 生成，完整提示词在 docs/drive-wallpaper.md。

本次发布文件 SHA-256 为 `79446b93d2515d78d9abfddf53685c986a9ffad87ada80c5c6b679b9f4c0a115`。成品共 36 个 Phoenix 条目，UBIFS 为 219 个逻辑擦除块，保留原有 210 组硬链接。接收端装载测试中 H.264 插件注册成功，原有多媒体库报告部分非目标插件缺失，包括 WMV3。尚未实测硬件解码和扬声器。
