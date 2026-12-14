# T113-i / M238HVN03.3 投屏接收端实验版

适用底板为 2026-12-07 版，显示沿用 R6 双路 LVDS。可先在 R6 上临时运行，重启即清除 /tmp 中的程序。集成构建会把程序安装到 /usr/bin，启动方式仍是手动运行。

| 路径 | 已写入的功能 | 还需实测或补充 |
| --- | --- | --- |
| CarPlay / Android Auto | AutoKit 兼容 USB 盒主机端，初始化、心跳、接收 H.264 与 PCM、可选单指触摸 | 手机与盒子完成配对和认证，依赖盒子型号、固件与手机支持。未实现手机直连协议 |
| CarLife v1 | T113 直接连接指定手机 IPv4，六通道协商、请求启动 H.264、媒体和导航 PCM、单指触摸 | 要求手机端支持旧版局域网服务。未验证新版 CarLife+，未实现厂商认证、语音上传或混音 |
| ICCOA Carlink | 暂未接入 | 还需要兼容 Linux ARMv7 的协议实现及配对测试 |
| MP4 回放 | 电脑用 FFmpeg 生成 720p30 H.264 和 48 kHz 立体声，按接收盒消息格式发给板子 | 仅用于检查板端音画，不执行手机会话 |

## 在原板上临时运行

1. 停止其他占用视频层的播放器。将 U16 用数据线接电脑。USB0 的 CC 引脚下拉，接电脑时作为 USB Device。USB1 Host 的数据线在 J3.83、J3.84，当前底板未布到可插接收盒的 Host 口。保持正常板端供电。
2. 在可信调试电脑上运行 `adb devices -l`。如果没有 T113M238，可在 DEBUG1 串口的 root shell 上运行随压缩包附带的 `enable-usb-adb.sh`，也可直接粘贴脚本内容。它仅为本次启动配置 U16 ADB。调试结束后拔线或重启。
3. 在解压目录打开 PowerShell。需要 Python 3.9+、Android platform-tools 的 adb。下面各条命令独立运行，一次选择一种模式。若序列号不同，加 `--serial 实际序列号`。

### 先用视频回放，检查硬解、显示和音频

电脑的 FFmpeg 需提供 libx264。把路径换成带声音的 MP4。

```powershell
python projection_bridge.py --deploy .\m238-projection --replay "D:\demo.mp4" --seconds 8
```

脚本将程序推到板上 /tmp，退出 TCON 内置测试图，启动本机环回监听，再建立临时 ADB 转发。回放支持 1 到 30 秒。日志中的 NAL 数只表示已提交给播放器的单元数，不能用于推断实际帧率或丢帧率。

### 使用 CarPlay 或 Android Auto 接收盒

盒子插电脑。确认它适配 AutoKit 主机协议，USB ID 为 `1314:1520` 或 `1314:1521`，且提供接口 0 的双向 bulk 端点。仅凭商品名或 VID/PID 不能保证固件兼容。普通车载有线转无线适配器可能要求主机已经具备 CarPlay。

```powershell
python -m pip install pyusb libusb-package
python projection_bridge.py --deploy .\m238-projection --keys
```

Windows 下需要该盒子接口可由 WinUSB/libusb 访问。无需改变 T113 ADB 的驱动。按盒子说明在手机上完成蓝牙配对或使用其有线接口。程序请求 5 GHz Wi-Fi、盒子麦克风和 USB 音频，显示盒子上报的蓝牙名称与手机类型。Windows 控制台聚焦后，WASD 移动，Enter 确认，Backspace 返回，H 主页，空格控制播放。响应取决于盒子及手机。Ctrl+C 结束。重新插拔盒子后重新运行。

### 试旧版 CarLife 局域网

板子与手机要能在同一可信局域网互通。手机打开支持该协议的 CarLife 车机互联服务。把下方示例 IP 换成**手机的地址**。本模式下电脑只用于部署及查看日志。

```powershell
python projection_bridge.py --deploy .\m238-projection --carlife 192.168.1.50
```

依次连接 7240、8240、9240、9241、9242、9340 端口。连接拒绝时先核对手机服务和网络隔离情况。版本拒绝、需要认证或协商超时会结束本次尝试。客户端不提供新版认证材料。

## 手动调试

不使用自动部署时，在电脑第一窗口执行以下两条命令。第二窗口运行 `python projection_bridge.py --keys` 或带 `--replay` 的命令，省去 `--deploy`。

```powershell
adb -s T113M238 push m238-projection /tmp/m238-projection
adb -s T113M238 shell "chmod 755 /tmp/m238-projection && /usr/bin/m238-lvds-test normal && exec /tmp/m238-projection --relay"
```

已将程序装进 rootfs 时可直接在板端执行。下方最后两行按接入方式二选一。USB 直连模式仅适用于已有可用 USB Host、VBUS 供电及数据走线的硬件。程序通过 Linux usbfs 访问接收盒。

```sh
/usr/bin/m238-lvds-test normal
/usr/bin/m238-projection --carlife 192.168.1.50
/usr/bin/m238-projection --usb
```

如果另接触摸屏，可在板端命令末尾加上实际的 /dev/input/eventN 节点。仅支持未旋转的单指坐标。当前裸屏不带触摸层。音频输出使用 ALSA default，一次处理一种格式，尚未验证功放、话筒或多音轨混音。请仅在台架和可信网络中测试。

## 构建与验证

压缩包带有基于 dd75e65 的 Git 补丁。若已在投屏分支，直接按仓库 README 编译即可。若从原 R6 分支开始，在 Linux 执行以下命令，再按仓库 README 应用 overlay。

```sh
git clone -b feature/m238hvn03-dual-lvds-r6 https://github.com/dshanpi/mCore-T113i_TinaSDK5.git
cd mCore-T113i_TinaSDK5
git switch -c feature/m238-projection-receiver dd75e65
git am /path/to/m238-projection.patch
```

板端源码位于 `overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/`。post-build.sh 使用 TinaSDK 的 arm-linux-gnueabi-g++、libsdk_player、libsdk_base、libasound 和 pthread。视频通过 AWStreamPlayer 同步提交 Annex B NAL，目标显示区域为 1920×1080。原始 R6 镜像不含此程序。

在 Linux 仓库根目录做本机模拟测试，需 g++、Linux UAPI 头及 Python 3。测试仅绑定环回地址。测试编译使用文件保存接收内容，跳过硬件播放器。

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Werror -DPROJECTION_CAPTURE overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/projection.cpp -o /tmp/m238-receive-test
python3 -B scripts/test_projection.py /tmp/m238-receive-test
```

2026-12-14 已完成 ARMv7 交叉编译、模拟手机类型 3 和 5、CarLife v1 模拟端协商与拒绝、分片及截断处理测试。另用 4 秒样片测试接收盒消息流，FFmpeg 解码前后 120 帧逐帧 MD5 一致，PCM 768000 字节一致。尚无真机端到端结果。未引入第三方设备私钥、认证证书或预编译协议库。

## 协议参考

- [node-CarPlay 消息定义与主机交互](https://github.com/rhysmorgan134/node-CarPlay/tree/670f19eda2a0b0047a5a538b9602b263f442433a)，MIT 授权声明保存在同目录 node-CarPlay-LICENSE.txt。
- [CarLife 旧版消息编号、网络头和 protobuf 字段](https://github.com/qiyunjzz/carlifeLIB/tree/fdf8310bf1b6f0c4c247d848793832c016607561/carlifLib/carlifelibsourcecode/trunkbin)，本项目自行实现所用的字段编解码，未打包该项目代码或库。
