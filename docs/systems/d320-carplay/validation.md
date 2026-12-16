# D320 R4 实板验证记录

**2026 年 12 月 16 日，R4 本地调试镜像。** 测试组合为 mCore-T113iW、TEST PLUS V1.1、512 MiB DRAM、W25N02KV 256 MiB SPI NAND、3.2 英寸 D320 模组。使用 [固定源码](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/a2e811efe6c1f811a265682213094e34eb1e22fd)，完整文件名和哈希见 [R4 校验页](downloads.md)。

## 哪些结果属于哪一版

| 版本 | 像素时钟 / 水平总长 | 当时在屏上看到了什么 |
|---|---|---|
| R1 显示诊断 | 24 MHz / 1050 | 五个触摸靶标点亮，轨迹跟手。启动进入色条测试 |
| R2a 车机 | 24 MHz / 1050 | 手机视频 1024 × 768，触控可操作。修复视频层反复重建后未再闪回 Qt，仍报告随画面变化的竖纹 |
| R3 | 50 MHz / 1050 | IRQ 接近每秒 60 次，实际灰屏。交替色块只见四条竖带 |
| R4 | 50 MHz / 1076 | Qt 界面、交替色块、移动方块和本地硬件视频均可见。真实手机和手指操作尚待复验 |

## 一眼辨认灰屏问题

观察下方图案的第一列，从上到下应是红、蓝、红、蓝、红、蓝。任一列从上到下变成同一种颜色时，即使串口有正常的刷新计数，也不能判定显示正确。

<div class="d320-checker" role="img" aria-label="预期测试图，奇数行为红绿蓝灰，偶数行为蓝灰绿红，共四列六行"><span></span><span></span><span></span><span></span><span></span><span></span></div>

这是实测用图案的**布局示意**。实测时临时运行诊断程序，摄像头在 24 个格子的中心取样，R4 的 24 个结果都符合预期。日常开机会进入 Qt，测试图不会自动出现。

### 为什么没有继续追求整 60 Hz

保持四通道 RGB888、50 MHz、每通道 300 Mbit/s、厂家 32 条初始化命令和垂直时序不变。R3 尝试单独开启 DRQ、重新复位并初始化屏幕，仍无法恢复画面。切到新水平参数后能看到完整 Qt，恢复旧参数又灰屏，重新设置新参数后再次恢复。

| 比较项 | R3 | R4 |
|---|---|---|
| 水平同步 / 实际后沿 / 前沿，像素 | 5 / 11 / 10 | 8 / 20 / 24 |
| Tina `lcd_hbp` / `lcd_ht` | 16 / 1050 | 28 / 1076 |
| 同步加后沿 / 前沿，时间 | 320 / 200 ns | 560 / 480 ns |
| BSP 默认 DRQ | 关闭 | 启用，阈值 3 |
| 计算刷新率 | 59.823 Hz | 58.377 Hz |

Tina 的 `lcd_hbp` 含同步宽度。R4 的 1076 像素行长按 RGB888 分到四通道，每通道每行 807 字节。垂直方向为同步 2、后沿 20、有效 768、前沿 6，共 796 行。用 `50000000 / (1076 × 796)` 得到约 58.38 Hz。BSP 自动设置 DRQ，开机无须手动写寄存器。

这次对照验证了整组参数的影响，不能单独认定是哪一项引起灰屏。模组资料与控制器通用时间表的适用范围见 [时序核对与对照试验](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/2deb81238fce2223bbd0232536c7ce12a3abd281/profiles/d320-carplay/TIMING-AUDIT.md)。

## R4 上板结果

| 项目 | 本次实测 | 仍需注意 |
|---|---|---|
| 启动 | LYNX 整机烧录成功，首次启动 Qt 完整。恢复本板独立配置后软件重启再次显示 | 未做独立电源断电冷启动 |
| 刷新 | 运行时间从 40.67 s 到 849.84 s，IRQ 从 2322 到 49557。平均 58.375 次/秒 | `err` 从 1 到 1，`skip` 从 150 到 150。这里读的是控制器计数，未用仪器实测 DSI |
| 运动图 | 灰底黑白方块移动并停留，共 300 步，抽样未见持续宽竖线或停留残影 | 不能排除轻微拖尾或单帧重影 |
| 触摸 | GT9xx 枚举到 `event2` | 尚待复测实际点击、拖动和坐标 |
| 无线 | 5 GHz 热点在信道 36，蓝牙保留已有配对，约 5 分钟后停止新设备发现 | 手机未参加本轮，连接重试十次报 `Host is down` 后进程退出 |
| USB | 启动初期 Hub 断开并重新枚举数次，后来看到下游设备 | 原因未确定，需复验稳定性 |

### 本地视频测到了什么

临时测试程序使用与接收端一致的 `projection-output.h` 和 AWStreamPlayer，以每秒 30 个访问单元提交本地 H.264。视频源、裁剪和输出都是 1024 × 768，实拍能看到网格和不同位置的移动方块。程序退出后回到 Qt，背光恢复至 50/255。

540 个访问单元用时 18.094 秒，播放器日志有 538 条 `SHW`。另一次试验停送 450 ms 后仍为 538，再送下一轮前两个访问单元，计数依次变为 540、541。这符合有缓冲时的表现。仅凭 `SHW` 无法计算屏幕实际丢帧率，也无法确认手机无线传输质量。

## 不接手机，在板上复测硬件解码

这项可选练习只用本地生成的几何图案。需要已运行 R4 的开发板、[应用编译环境](build.md) 和一台装有 FFmpeg（含 libx264）的电脑。演示前请先结束手机会话，并避免手机在测试中自动回连。若只想验证屏幕和触摸，可跳过这一节。

### 1. 在 Ubuntu 生成 6 秒测试片段

沿用编译页的 `OUT`、`SRC` 和 `HOST_DIR`。新建工作目录，在此目录保存 [诊断程序源码 d320-r4-decode.cpp](../../public/examples/d320-r4-decode.cpp)，使用原始文件名。也可用以下命令取源码并核对内容。

```bash
mkdir "$OUT/video-test" && cd "$OUT/video-test"
curl -fL https://dshanpi.github.io/mCore-T113i_TinaSDK5/examples/d320-r4-decode.cpp -o d320-r4-decode.cpp
echo '8b716ea83144491c34beaeb7847e4de758861f8e5797f99ef743b25c627a5df9  d320-r4-decode.cpp' | sha256sum -c -
```

看到 `OK` 后继续。若未安装工具，可先在 Ubuntu 的终端执行 `sudo apt-get install curl ffmpeg`。以下命令在新目录运行一次。

```bash
ffmpeg -hide_banner -loglevel error -nostdin \
  -f lavfi -i 'color=c=0x233449:s=1024x768:r=30:d=6,drawgrid=width=128:height=96:color=0x67798f:t=2,drawbox=x=0:y=0:w=1024:h=8:color=0x009977:t=fill' \
  -f lavfi -i 'color=c=0xe77835:s=176x176:r=30:d=6,drawbox=x=24:y=24:w=128:h=128:color=0xfff7e8:t=8,drawbox=x=72:y=72:w=32:h=32:color=0x27374c:t=fill' \
  -filter_complex "[0:v][1:v]overlay=x='48+746*(1-cos(t*PI/3))/2':y='296+128*sin(t*PI/3)':shortest=1" \
  -frames:v 180 -pix_fmt yuv420p -c:v libx264 -profile:v baseline -preset veryfast -crf 19 \
  -x264-params "aud=1:bframes=0:repeat-headers=1:keyint=90:scenecut=0" -f h264 r4test.h264
```

程序按四字节起始码和 AUD 分割视频，要求文件从第一个 AUD 开始，正好有 180 个访问单元，总长不超过 1 MiB。用下面的命令检查片段并编译 ARM 程序。

```bash
python3 - <<'PY'
from pathlib import Path
b = Path('r4test.h264').read_bytes()
aud = bytes([0, 0, 0, 1, 9])
if not b.startswith(aud) or b.count(aud) != 180 or len(b) > 1048576:
    raise SystemExit("Check Annex B and AUD settings")
print("180 AU OK")
PY
```

```bash
"$HOST_DIR/bin/arm-linux-gnueabi-g++" -std=gnu++17 -Os -s \
  -fdata-sections -ffunction-sections -Wl,--gc-sections -Wall \
  -I"$SRC/overlay/buildroot/buildroot-201902/board/m238hvn03-lvds" \
  -pthread d320-r4-decode.cpp -lsdk_player -lsdk_base -lasound -o d320-r4-decode
sha256sum d320-r4-decode r4test.h264
```

### 2. 将两个文件复制到板端

把 `d320-r4-decode` 和 `r4test.h264` 复制到 U 盘根目录，安全弹出，再插入底板 USB1 Host。已配置其他文件传输方式时，也可直接把两份文件传到板端 `/tmp/`。不要覆盖其他人正在使用的文件。

在**板端串口**用 `mount` 查 U 盘是否挂载。若已挂载，把下面的 `/mnt/usb` 换成实际挂载点。没有挂载时不要猜设备号，改用已确认可用的传输方式。

```sh
USB_DIR=/mnt/usb
cp "$USB_DIR/d320-r4-decode" "$USB_DIR/r4test.h264" /tmp/
sha256sum /tmp/d320-r4-decode /tmp/r4test.h264
```

### 3. 播放三轮并观察退出

核对板端两个哈希和主机分别一致，确认 `fbset` 为 1024 × 768，Qt 首页静止。只运行自己编译的文件。板端执行以下命令，若提示接收端忙，先等手机会话退出。

```sh
if pidof t113-wireless >/dev/null || grep -q streaming /run/t113-wireless/state 2>/dev/null; then
    echo "Receiver busy, skip test"
else
    chmod 700 /tmp/d320-r4-decode && /tmp/d320-r4-decode
fi
```

测试应显示网格和移动的橙色方块，共三轮、约 18 秒。终端末尾应出现 `DONE 540`，目视确认退出后回到 Qt。没有该行时先检查文件路径、访问单元数量与 `libsdk_player`，打印成功仍需要看屏。以上操作只使用临时文件，不会设置开机自启。测试片段在电脑上重新生成过，内容与上板时使用的片段一致。诊断程序在配套工具链上复编后哈希也一致。

## 在自己的板子上复验

| 步骤 | 通过条件 | 建议记录 |
|---|---|---|
| 1. [确认硬件](wiring.md) 与 [版本](downloads.md) | 实物、NAND、镜像与目标对应 | 版本、IMG 哈希和模组板号 |
| 2. [不接手机启动](quickstart.md) | Qt 文字和四角完整，约 10 秒新增 584 个 IRQ，无持续新增错误 | `fbset` 和前后两次计数 |
| 3. [手指测试](use.md) | 能关闭弹窗、重新打开，点击和滑动与手指一致 | 有无误触、反向或偏移 |
| 4. 手机及音频 | 手机实际进入车载界面，地图停住后无明显竖纹，播放曲目连续，退出后可再次连接 | iOS 版本、重连次数、听感和异常发生步骤 |
| 5. 重启与长时间运行 | 软件重启、关机后独立上电、持续运行均能稳定显示，外设仍可用 | 分别记录次数、时长和新增错误 |

无法做的项目请注明“未测”。空白板需要先取得成套文件，自编译版本还要明确使用的工具链、应用、DTB 和根文件系统来源。当前尚未从一份新下载的基础 SDK 独立重建整套系统。更多原始结论见 [分版本验证记录](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/2deb81238fce2223bbd0232536c7ce12a3abd281/profiles/d320-carplay/VERIFICATION.md)。
