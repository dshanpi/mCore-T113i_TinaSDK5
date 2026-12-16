# D320 CarPlay R3 候选：应用与镜像组装

适用 **mCore-T113iW + TEST PLUS V1.1 + D320FPC2403**，512 MiB DRAM、W25N02KV 256 MiB SPI NAND。所有命令在 Ubuntu 20.04 x86_64 构建机运行，不能在板端串口执行。

本入口把本分支的 Qt 界面、无线接收端和发现服务从源码编译，再交给 [rootfs 制作脚本](README.md)。它依赖已经准备好的 Tina5 Buildroot 工具链、媒体库和干净 R6 rootfs 种子，**不是已完成验收的全新 SDK 一键重建流程**。此前接收端和 Qt 的编译记录不能代替当前三应用组合及 R3 整机的构建记录；尚未从全新 SDK 到 R3 最终镜像完整执行一遍。镜像启动、手机视频和音频结果以最终镜像验收记录为准。

R3 是 **待测候选**：屏参计划为 `50 MHz / (1050 × 796)`，名义刷新约 59.823 Hz；HSPW=5、Tina HBP=16（含 HSW）和厂家 INIT 保持不变。依据与尚未消除的资料口径冲突见[时序审查](TIMING-AUDIT.md)。R1/R2/R2a 的 24 MHz 历史事实不变，本文命令不表示 R3 已烧录或已解决重影。

## 先准备输入

| 输入 | 要求与取得方式 |
|---|---|
| 差异源码根目录 | 本分支完整目录，保留 `overlay/`、`profiles/` 和 `meta/`；不能只复制本脚本 |
| Tina5 基础 SDK | [论坛下载](https://forums.100ask.net/t/topic/7393)，本轮目录 `T113-tina5v1.2-sdk`；组件清单见 `meta/source-manifest.xml` |
| `HOST_DIR` | 上述 SDK 已构建好的 `out/t113_i/dshanpi_mcorew/buildroot/buildroot/host`，必须含 ARM GCC/G++、qmake 和对应 sysroot |
| `ALLPLAY_SRC` | [AllPlay](https://github.com/UnmetDecade/AllPlay) 的 Git 工作副本，HEAD 固定为 `9086b0d52c22e3cde3ff8e80872d9fba4590fb71` |
| 新应用输出目录 | 尚不存在，位于源码、工具链和 AllPlay 目录之外；输出路径和 `HOST_DIR` 不含空格 |
| 配套内核与模块 | 本次 R3 的 D320 内核、50 MHz DTB 及模块输出；不可混用 R1/R2a 的旧 DTB 或 R6 的 `5.4.61+` 模块。构建机制参考 [D320 内核与镜像构建](../d320-test/BUILD.md)，其中 R1 路径及屏参是历史例子 |
| 干净 R6 种子 | `r6b-demo-rootfs-audit.tar`，111,749,120 bytes，SHA-256 `82dd30fc998c416febc99079bcb48683e3d42d9e58b376571ebea53812046db6` |

种子和 R6 打包基线没有放在 Git 仓库里，必须从该版配套材料或维护者取得；公开 SDK 下载入口不能代替它们。不能用已恢复设备身份的运行板导出文件代替干净种子。

应用构建依赖 Bash、Git、Python 3、GNU Make、tar 和 coreutils。sysroot 必须有 Qt5 Core/Gui/Widgets/Network、BlueZ、D-Bus、OpenSSL、ALSA、FAAD2、Opus，以及全志 `sdk_player`、`sdk_base` 的头文件和链接库。脚本会在编译前检查常用入口；缺项时先完成基础 SDK 对应包的构建，不能用电脑上的 x86 库补齐。qmake 必须使用 `HOST_DIR/bin/qmake`，不能换成系统 Qt。这里没有新增私有身份输入，也不会连接或修改开发板。

## 编译应用

在新目录获取固定的公开上游源码：

```bash
git clone https://github.com/UnmetDecade/AllPlay.git /home/ubuntu/AllPlay-d320
git -C /home/ubuntu/AllPlay-d320 checkout --detach 9086b0d52c22e3cde3ff8e80872d9fba4590fb71
```

下面路径是示例，按实际位置调整。第一个参数为本分支源码根目录，第二个参数为新的应用输出目录：

```bash
d320_source=/home/ubuntu/mCore-T113i_TinaSDK5
d320_apps=/home/ubuntu/T113-SDK/d320-apps-r3
HOST_DIR=/home/ubuntu/T113-SDK/T113-tina5v1.2-sdk/out/t113_i/dshanpi_mcorew/buildroot/buildroot/host \
ALLPLAY_SRC=/home/ubuntu/AllPlay-d320 \
JOBS=2 \
bash "$d320_source/profiles/d320-carplay/build-apps.sh" "$d320_source" "$d320_apps"
```

脚本从固定提交 `git archive` 展开上游公开源码，忽略 AllPlay 工作区的未提交文件；本分支适配代码使用当前实际文件内容，复制到新输出目录并逐项记录 SHA-256。这样可以在尚未提交适配修改时追踪真实输入，而不是把 Git HEAD 当作全部源码身份。

无线接收端调用现有 `wireless/build.sh`：应用本分支适配，重新编译全部上游对象，链接 `t113-wireless` 和附带诊断工具，并复制此次 sysroot 的 FAAD/Opus 运行库。发现服务从本次快照的 `wireless/discover.c` 交叉编译，链接同一 sysroot 的 D-Bus 库，生成 `t113-discover`。Qt 使用 `qmake ../adapter/cockpit/drive.pro`，随后 `make -j2`。`JOBS` 只控制 Qt；现有无线构建脚本固定四路并行。

成功后看到 `Build completed`，并得到：

```text
d320-apps-r3/
  adapter/                    # 本轮适配源码与界面资源快照
  upstream/                   # 固定公开提交的源码
  qt/m238-drive               # Qt ARM 界面
  wireless/t113-wireless      # 完整重编译的无线接收端
  wireless/runtime-lib/       # 与 receiver 同次准备的 FAAD、Opus 库
  discover/t113-discover      # 与 receiver 配套重编译的发现服务
  app-paths.env               # 下一步可 source 的四个绝对路径变量
  app-SHA256SUMS              # 应用与运行库哈希
  source-SHA256SUMS           # 上游归档与适配输入哈希
  toolchain.txt               # 工具版本、Qt 路径、运行库输入哈希
  qt-build.log
  wireless-build.log
  discover-build.log
```

编译失败时先看相应日志。若提示已有输出目录，保留它用于定位问题，再换一个新目录，不要混合前后两次对象文件。`app-paths.env` 只会在三项应用构建及 ARM ELF 检查都通过后生成，包含 `DRIVE_BINARY`、`RECEIVER_BINARY`、`DISCOVER_BINARY`、`RUNTIME_LIB_DIR`。

## 交给 rootfs 制作脚本

Qt 的图片和字体从 `/usr/share/m238-drive` 读取。当前 `build-rootfs.sh` 保留 R6 种子中的 `alpine.png`、`DriveSC.ttf`、`Clock.ttf`、`OFL.txt`，不从 `adapter/cockpit/` 自动覆盖资源。此轮只改界面代码；若以后修改资源，需同时更新组装脚本及输入记录。

先准备好与本次 R3 镜像配套的 D320 内核输出。以下 `d320_work` 是示例目录，不代表已有可下载产物。内核构建机制参照 [D320 构建说明](../d320-test/BUILD.md)，执行时使用本次 R3 源码、配置和独立产物；该页的 R1 旧 DTB 不能用于本次 50 MHz 验证。

```bash
source "$d320_apps/app-paths.env"
cd "$d320_apps"
sha256sum -c app-SHA256SUMS
cd "$d320_source"
d320_work=/home/ubuntu/T113-SDK/d320-build-r3
sudo env \
  MKFS_UBIFS=/home/ubuntu/T113-SDK/T113-tina5v1.2-sdk/build/bin/mkfs.ubifs \
  KERNEL_OUT="$d320_work/kernel-out" \
  DRIVE_BINARY="$DRIVE_BINARY" \
  RECEIVER_BINARY="$RECEIVER_BINARY" \
  DISCOVER_BINARY="$DISCOVER_BINARY" \
  RUNTIME_LIB_DIR="$RUNTIME_LIB_DIR" \
  T113_RELEASE_NAME=R3 \
  T113_DISPLAY_TIMING='50 MHz / (1050 x 796), nominal 59.823 Hz; pending board validation' \
  T113_SOURCE_REVISION="$(cat "$d320_apps/adapter-revision.txt"); see application source-SHA256SUMS" \
  bash profiles/d320-carplay/build-rootfs.sh \
    /home/ubuntu/T113-inputs/r6b-demo-rootfs-audit.tar \
    /home/ubuntu/T113-SDK/d320-rootfs-carplay-r3
```

rootfs 脚本还依赖 kmod、binutils 和 SDK `mkfs.ubifs`，会检查新内核模块的 release，安装配套应用及音频库。`DISCOVER_BINARY` 必须显式传入 `sudo env`；缺失或与 R6 种子的旧发现服务哈希相同时停止，不能退回种子版本继续组装。`application-install.json` 记录三项应用的 `source_sha256`、`seed_sha256`、`installed_sha256` 和 `installed_bytes`，`rootfs-input-SHA256SUMS` 也包含新发现服务。

`T113_RELEASE_NAME` 与 `T113_DISPLAY_TIMING` 只控制 rootfs 版本说明，不设置硬件时钟；省略时是开发快照/查看配套 DTB 的提示，不能由文字推断实际刷新率。输出 `rootfs.ubifs` 后仍需与同次 D320 `zImage`、`sunxi.dtb`、`vmlinux` 和固定 R6 打包基线组装，具体机制见 [D320 打包说明](../d320-test/BUILD.md)。应用编译通过不等于镜像已经打包或烧录。

## 本轮功能变化与验收边界

Qt 根据 framebuffer 的实际可见尺寸适配布局，D320 为 1024×768；触摸转换到既有输入协议的逻辑坐标范围。接收端读取同一 framebuffer 尺寸用于 CarPlay 视频协商与显示目标，D320 请求原生 1024×768@30，HDMI 保留 1920×1080@30。接口中的 30 是请求帧率，不能作为 D320 面板刷新率或实测吞吐量的结论。

历史版本的应用编译、界面预览与隔离输入检查不替代 R3 验证。R3 最终镜像需实测启动、真实触摸、手机连接、视频比例、显示重影和音频连续性。接收端的 `H264 config 1024x768` 日志只反映配置值，不能证明 iPhone 实际发出 1024×768。应结合 `/sys/class/disp/disp/attr/sys` 的视频源 `fb/crop` 或播放器实际解码尺寸记录；1920×1080 源画面被拉伸到 1024×768 不算原生 4:3 协商通过。

公开组装输入不包含证书、私钥或配对数据库，编译和打包无需这些材料。已授权测试板的独立身份保管不属于本脚本；不能因干净镜像可以开机就声称其已经完成手机认证。发布时应把实际镜像、对应差异 SDK、构建输入哈希及该镜像验证记录放在同一个版本下。
