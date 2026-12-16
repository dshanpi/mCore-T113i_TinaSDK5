# D320 开机 CarPlay 演示配置（R3 待测候选）

本配置面向 **mCore-T113iW + TEST PLUS V1.1 + D320FPC2403 原生 DSI 屏**，目标为 512 MiB DRAM、W25N02KV 256 MiB SPI NAND。接线、屏参和触摸管脚沿用 [D320 显示配置](../d320-test/README.md)。J9 此时接 D320 模块，不接 LT9611 HDMI 模块。

本 profile 当前准备 **R3 待测候选**：开机进入适配 1024×768 屏幕的 Qt 界面，启动 Wi-Fi、蓝牙、热点和底板模拟音频，为 CarPlay 演示准备接收端。R1 的色条/触摸诊断自启不再运行。R3 拟采用 `50 MHz / (1050 × 796)`，名义刷新约 **59.823 Hz**；本页不代表 R3 已完成构建、烧录或实板验收。rootfs 脚本只负责组装干净文件系统，版本文字不能代替配套 kernel/DTB 的实际屏参。

R3 的显示验证目标是检查 R2a 仍存在的、随画面内容变化的竖纹/重影。保留厂家 INIT 和现有 HSPW/HBP，以单独比较时钟变化；依据与限制见[时序审查](TIMING-AUDIT.md)。接收端与发现服务也作为同一次应用构建的配套输入安装，不能沿用种子中的旧发现服务。构建、写入、显示、触摸、手机连接和音频均须分别记录结果，不能借用旧版或 HDMI 系统的验收结论。

## R2 问题与 R2a 修复状态

R2 已烧录启动并接通 CarPlay。该轮实测已确认 iPhone 实际视频源为 **1024×768**，用户也已确认真实触摸能够操作；这不是仅凭配置字符串判断的原生分辨率。

已定位一处闪画面原因：iPhone 的 H.264 `avcC` 中，SPS 的 `level_idc` 在 `0x1f` 与 `0x20` 之间变化。旧 receiver 看到头部字节变化就调用 `output.reset`，重建播放器和视频层；视频层短暂消失时会露出底下的 Qt 界面。

R2a 在仅有 SPS level 变化时保留现有 Output/播放器，并重新注入更新后的 SPS；其他需要重建的配置变化仍保留对应处理。Qt 在视频 streaming 期间停止绘制，保留触摸输入，减少底层界面刷新对显示的干扰。

**R2a 完整镜像已烧录并校验成功，软件重启后自动进入 CarPlay 界面。用户当时确认“触摸正常，不再闪烁或跳出 Qt”。** 后续用户重新连接后确认不再闪烁，但仍报告随画面内容变化的竖纹，形容为重影/拖影；该问题尚未关闭。独立断电冷启动、无人操作手机自动重连、音频听感及长期稳定性仍待验证。历史热更新数据与完整镜像数据分开记录，详见[验证记录](VERIFICATION.md)。这些是 R2a 记录，不能改写成 R3 通过。

R1、R2、R2a 的历史镜像沿用 `24 MHz / (1050 × 796)`，名义刷新率约 **28.715 Hz**，不追溯改写为 50 MHz。CarPlay 的 30 fps 请求不是面板实测刷新率；R3 的 59.823 Hz 也只是屏参计算值，不表示手机视频已变为 60 fps。

## 启动内容

从固定的干净 R6 tar 重新解包，保留这些已有启动项：

| 文件 | 用途 |
|---|---|
| `S25cedar_dev` | 为硬件视频解码准备 Cedar 设备节点 |
| `S35aic8800` | 加载 AIC 无线模块，启动蓝牙 |
| `S47testplus-audio` | 配置 TEST PLUS 底板 LINEOUT → 功放输出 |
| `S98test-mode` | 在 `/etc/t113-demo-mode` 存在时等待无线就绪并启动热点 |
| `S99m238lvds` | 在 `/dev/fb0` 启动 Qt 界面；保留历史文件名，实际输出为 D320 DSI |

完全删除 `S32lt9611`，不再让 HDMI 桥初始化占用 DSI 屏相关资源；删除 `S99d320-test`、诊断程序和 `/etc/t113-test-mode`。保留种子内的 `/etc/t113-demo-mode`，因此不会因为测试标记而开启旧测试 ADB。Qt、接收端和发现服务通过明确输入安装到 `/usr/bin/m238-drive`、`/usr/bin/t113-wireless` 和 `/usr/bin/t113-discover`。

R3 组装必须显式提供 `DISCOVER_BINARY`，没有默认回退，且拒绝与 R6 种子中旧发现服务哈希相同的输入。`application-install.json` 记录三项应用的输入、种子及安装后哈希；ELF、D-Bus 动态库检查和逐字节安装校验只能确认组装输入，不能证明手机连接已恢复。

公开 rootfs 不含证书、私钥、配对数据库或设备身份。没有身份材料的全新板可以进入界面和准备无线链路，但不能把这称为已经完成手机认证。已授权测试板的独立配置由维护者另外处理，本脚本不会读取或恢复任何私有备份，也不提供私有材料输入参数。

## 必须安装同内核模块

已检查的干净 R6 种子中，`aic8800_bsp.ko`、`aic8800_fdrv.ko`、`aic8800_btlpm.ko` 的 vermagic 是 `5.4.61+ SMP preempt mod_unload ARMv7 p2v8`；独立构建 D320 内核的 release 是 `5.4.61`，新模块也为 `5.4.61`，`CONFIG_MODVERSIONS` 未开启。

因此，**不能只把 R6 的无线自启脚本恢复回来就认定 Wi-Fi/蓝牙可用**。`S35aic8800` 虽然会尝试带 `+` 和不带 `+` 的目录，但目录回退不能消除模块 vermagic 不一致。本脚本要求 `KERNEL_OUT` 指向将与镜像配套的那次内核构建目录，按 `modules.order` 安装全部新模块，逐个检查 release，并要求三个 AIC 模块齐全；同时重建依赖索引。不得用强制加载选项跳过匹配检查。

模块安装保持 `/lib/modules/<release>/*.ko` 平铺布局，以匹配现有 `S35aic8800` 的直接加载路径。旧模块集合及索引整体替换，避免同名旧文件被优先加载。内核源码路径链接不放入新模块目录。安装结果及哈希记录在 `module-install.json`。

可选环境变量 `MODULE_STRIP` 指定 ARM 交叉工具链的 strip 程序。设置后只对 staging 中的新副本执行 `--strip-debug`，不改动 `KERNEL_OUT` 的原模块；之后重新检查 vermagic。记录分别保存 `source_sha256`、`installed_sha256` 和前后大小，安装产物应使用 `installed_sha256` 校验。未设置时完整保留模块。

### 接收端与音频动态库配套

`wireless/build.sh` 在生成 `t113-wireless` 时，会一并复制 `runtime-lib/libfaad.so.2`、`runtime-lib/libopus.so.0`。新 receiver 必须与这两份实际构建库配套；不能因为 SONAME 一样就默认旧种子中的库相同。

- 未设置 `RUNTIME_LIB_DIR`：脚本查找 receiver 同目录的 `runtime-lib/`，要求两份库分别与干净种子逐字节一致；缺库或哈希不同即停止。
- 设置 `RUNTIME_LIB_DIR`：明确安装该目录中的两份构建配套库，替换种子的对应文件。不要把任意第三方同名库当作构建配套库。

两种方式都会检查 receiver 的 `DT_NEEDED`、库的 ARM32 ELF 格式和 SONAME，并在 `runtime-libraries.json` 中记录源库、种子库和最终安装库的 SHA-256。这样可以确认所选库已配套安装，实际解码仍需实板验证。

## 在 Ubuntu 制作 rootfs

依赖 Ubuntu x86_64、Bash、Python 3.8+、GNU tar/coreutils、binutils（提供 `readelf`）、kmod（提供 `modinfo`、`depmod`）和 SDK 的 `mkfs.ubifs`。这里不会编译内核或应用；开始前应已有本次 R3 D320 内核及模块，以及同次构建的 Qt、接收端、发现服务和配套 `runtime-lib/`。应用构建方法见[BUILD.md](BUILD.md)。应用输入会检查为 ARM32 little-endian ELF，但 ELF 格式检查不能证明界面尺寸、触摸映射和视频缩放正确。

使用同一份 `r6b-demo-rootfs-audit.tar`：111,749,120 bytes，SHA-256 为 `82dd30fc998c416febc99079bcb48683e3d42d9e58b376571ebea53812046db6`。脚本强制校验此哈希，不接受运行板导出的根文件系统。种子未包含在 Git 仓库中，需要从配套交付材料或维护者取得。基础 Tina5 SDK 的公开入口为[论坛下载](https://forums.100ask.net/t/topic/7393)。

从差异源码仓库根目录执行；按实际文件位置修改下面路径。`d320_work` 必须指向已完成 R3 内核构建的目录，不能仅重命名旧目录；示例目录不是已交付产物：

```bash
d320_work=/home/ubuntu/T113-SDK/d320-build-r3
d320_apps=/home/ubuntu/T113-SDK/d320-apps-r3
source "$d320_apps/app-paths.env"
sudo env \
  MKFS_UBIFS=/home/ubuntu/T113-SDK/T113-tina5v1.2-sdk/build/bin/mkfs.ubifs \
  KERNEL_OUT="$d320_work/kernel-out" \
  MODULE_STRIP=/home/ubuntu/T113-SDK/T113-tina5v1.2-sdk/out/toolchain/gcc-linaro-5.3.1-2016.05-x86_64_arm-linux-gnueabi/bin/arm-linux-gnueabi-strip \
  DRIVE_BINARY="$DRIVE_BINARY" \
  RECEIVER_BINARY="$RECEIVER_BINARY" \
  DISCOVER_BINARY="$DISCOVER_BINARY" \
  RUNTIME_LIB_DIR="$RUNTIME_LIB_DIR" \
  T113_RELEASE_NAME=R3 \
  T113_DISPLAY_TIMING='50 MHz / (1050 x 796), nominal 59.823 Hz; pending board validation' \
  T113_SOURCE_REVISION="$(cat "$d320_apps/adapter-revision.txt"); see application source-SHA256SUMS" \
  bash profiles/d320-carplay/build-rootfs.sh \
    /home/ubuntu/T113-inputs/r6b-demo-rootfs-audit.tar \
    "$d320_work/rootfs-carplay-r3"
```

上例通过 `app-paths.env` 取得三项应用及运行库的四个绝对路径，并显式传入 `sudo env`；仅在当前 shell 中 `export` 不能保证这些变量被 sudo 保留。输入必须来自本次准备使用的配套产物，不能仅凭同名就复用 R2 旧接收端、种子发现服务或旧 HDMI 固定尺寸程序。`T113_RELEASE_NAME` 和 `T113_DISPLAY_TIMING` 只写入版本说明，不会修改 DTB；必须另行核对实际 kernel/DTB 的 50 MHz 屏参。若源码仍有未提交修改，应在配套构建记录中保留实际输入哈希，不能仅记录旧提交。新输出目录必须尚不存在；脚本需要 root 权限恢复 seed 内文件属主，但不会更改原 SDK、输入种子或内核构建目录。

成功后生成：

```text
rootfs-carplay-r3/
  rootfs/                       # 新的干净 staging 根目录
  rootfs.ubifs                  # 待与 D320 kernel/DTB 一起打包
  module-install.json           # 新模块 release、vermagic、SHA-256
  application-install.json      # Qt、receiver、discover 的源/种子/安装哈希
  runtime-libraries.json        # faad/opus 来源与安装哈希
  rootfs-input-SHA256SUMS        # 应用和保留启动项的 SHA-256
```

UBIFS 参数仍为 `-m 4096 -e 258048 -c 375 -F -x zlib`，只适用于本配置的既定 NAND/分区布局。后续参照 [D320 打包入口](../d320-test/BUILD.md) 将该 `rootfs.ubifs` 与本次配套的 D320 `zImage`、`sunxi.dtb`、`vmlinux` 组装为独立 R3 文件；该入口保留 R1 历史构建例子，不能将其旧 24 MHz DTB 或测试 rootfs 混入 R3。保留已有 R1/R2/R2a 产物，不覆盖旧版本，也不要重新拿 R6 的 HDMI DTB 替换。

## 按最终镜像验收

2026-12-16 对当前 `board.dts` 的静态检查确认：SDC1、UART1、rfkill、蓝牙低功耗节点及模拟 codec 三个节点仍启用。Wi-Fi 使用 PG0～PG5 SDIO、PB12 使能、PG10 唤醒；蓝牙使用 PG6～PG9 UART1、PG16/17 唤醒、PG18 复位，两者使用 PG11 32 kHz。D320 使用 PD0～PD9 DSI、PD19 屏复位、PB11 背光、PB10 触摸中断、PE17 触摸复位及 PD20/21 触摸 I²C，未发现这些启用节点间的管脚重叠。

DMIC、I²S、OWA、TWI3 均保持关闭；模拟 codec 的 `pa-pin-max=0`，不会把 PB10 当作功放使能；USB ID 的 PB11 配置也已注释，USB1 不再占用 PB12。该结论仅是当前 DTS 静态核对，不能代替无线关联、音频输出和触摸实测。

第一次启动应先看到 D320 Qt 界面，且 `S32lt9611` 与 `S99d320-test` 均不存在。串口可检查：

```sh
uname -r
cat /etc/t113-test-release
cat /run/t113-demo/state
ls /sys/class/net/wlan0 /sys/class/bluetooth/hci0
lsmod
tail -n 80 /run/m238-drive/drive.log
```

`/run/t113-demo/state` 为 `ready` 表示无线初始化和热点启动完成，不代表手机已认证或视频、音频已经可用。若为 `wifi-unavailable`，检查 AIC 模块日志与 vermagic；若为 `bluetooth-unavailable`，检查 `/run/t113-test/bluetooth.log`；热点失败查看 `/run/t113-test/hotspot.log`。不要将可能包含配对信息的完整运行日志直接发布。

原生 1024×768 视频源与真实触摸的已有确认属于前述历史镜像。R3 首先需读回 50 MHz 对应的实际时钟及 DSI 状态，记录刷新事件和错误计数，再在同一灰阶、文字、地图画面下复验随内容变化的竖纹/重影；不能仅凭 DE 截图清晰判断液晶实物正常。手机连接、SPS level 变化时的显示连续性、触摸、底板功放声音、软件重启与独立冷启动都需按 R3 分别复验。制作脚本中的已知私有路径检查只是一道有限检查，发布前仍需单独审查 rootfs 内容，并将镜像与对应差异 SDK 成套保存。

本次实板观察及整机未验收项见[验证记录](VERIFICATION.md)。
