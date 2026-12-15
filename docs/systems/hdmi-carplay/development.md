# 开发 HDMI / CarPlay 系统

**目前不能只靠公开材料，从零完整复现 R6-DEMO 整机镜像。** 论坛基础 SDK 尚未与本版的 122 个组件提交逐项核验，历史 R6 使用的整机打包组件也没有独立重建教程。

本页先带你解压源码、核对 SDK、应用差异，再说明已有匹配 SDK 时怎样编译。最后单独列出 R6 专用打包的缺口。适用硬件为 mCore-T113i＋TEST PLUS V1.1、512 MiB DRAM、W25N02KV 256 MiB SPI NAND 和 LT9611 HDMI。

## 1. 准备主机和下载文件

在 Linux 开发主机的 Linux 文件系统中操作，保留一份未修改的基础 SDK。包内包含符号链接，不要先用 Windows 解压再复制到 SDK。板级配置使用 x86_64 Linux 工具链；目前没有经过全新构建验证的主机发行版及宿主依赖安装清单，请同时保留基础 SDK 自带的环境说明。

从 [R6 下载页](downloads.md) 下载 `T113i_HDMI_R6_DEMO_sdk-diff.tar.gz`。在下载目录执行以下校验，看到 `OK` 后再解压：

```sh
printf '%s  %s\n' \
  47d22bddd3a599917b9f2b1a614af02189ba469feeb717cab95a0d34da81bfe4 \
  T113i_HDMI_R6_DEMO_sdk-diff.tar.gz | sha256sum -c -
```

从 [Tina5 T113 SDK 资料页](https://forums.100ask.net/t/topic/7393) 取得基础 SDK。不要叠加该帖另一款 **T113s3-Pro** 的扩展补丁。文件名中的 Tina 版本简称不能证明组件匹配，下一步必须检查提交。

| 项目 | 本版固定值 |
|---|---|
| Release | `hdmi-r6-demo-20261214` |
| 镜像构建源码 | `9cb64b6c3a19fd1b0ec16626176d36d385e70db5` |
| SDK 目标 | `t113_i / dshanpi_mcorew / linux-5.4 / buildroot` |
| Buildroot defconfig | `sun8iw20p1_testplus_hdmi_defconfig` |

## 2. 解压并检查基础 SDK

下面的 `SDK` 要改成**基础 SDK 工作副本的绝对路径**。后续命令在同一个终端执行；`PKG` 始终指向差异包目录，`SDK` 始终指向基础 SDK。

```sh
mkdir r6-sdk-diff
tar -xzf T113i_HDMI_R6_DEMO_sdk-diff.tar.gz -C r6-sdk-diff
export PKG="$(cd r6-sdk-diff && pwd)"
export SDK=/absolute/path/to/sdk-work-copy
python3 "$PKG/scripts/check_sdk_baseline.py" "$SDK"
```

压缩包没有额外的顶层目录，解压后应能直接找到 `$PKG/GETTING_STARTED.md`、`SDK-PAIRING.json` 和 `scripts/`。先读两份配套说明，再查看检查结果：

- `122 components, 0 revision/check failures, 0 modified worktrees`：组件提交及受跟踪文件状态通过，可继续。
- 出现 `FAIL`：停止，取得匹配的 SDK；不要直接覆盖来绕过检查。
- 出现 `WARN`：SDK 已有受跟踪文件修改，先核对或换用干净副本。此类警告不会使脚本返回失败。

检查只读 Git 提交和受跟踪文件状态，不能证明工具链、未跟踪文件和全部外部依赖已经齐备。SDK 还必须保留 `.repo` 目录与 `build.sh`，普通不含 Git 元数据的源码压缩包无法完成这项核对。

## 3. 应用差异，编译基础系统

确认上一步通过后执行：

```sh
"$PKG/scripts/apply_overlay.sh" "$SDK"
cd "$SDK"
./build.sh autoconfig -o buildroot -i t113_i -b dshanpi_mcorew -n default -k linux-5.4
./build.sh bootloader
./build.sh
```

每条命令成功后再执行下一条。覆盖脚本替换同路径文件，并检查文件哈希和符号链接；`patches/series` 是旧 LVDS 重放序列，不要再次应用。应用目录沿用 `m238hvn03-lvds` 名称，当前目标是 TEST PLUS HDMI。

这一步编译基础系统。尚未安装完整无线接收端，也没有启用 R6-DEMO 专用启动配置。全新 SDK 全量编译仍未验收；若底包或宿主环境不匹配，应先解决对应构建错误。

## 4. 检查工具链和接收端依赖

基础系统编译完成后，检查构建脚本实际使用的工具链和 sysroot。下面命令只检查文件，不修改 SDK；出现 `缺少` 时先补齐对应 SDK 构建依赖。

```sh
export HOST_DIR="$SDK/out/t113_i/dshanpi_mcorew/buildroot/buildroot/host"
SYS="$HOST_DIR/arm-buildroot-linux-gnueabi/sysroot/usr"
(
  set -eu
  for tool in gcc g++ ar; do
    path="$HOST_DIR/bin/arm-linux-gnueabi-$tool"
    test -x "$path" || { printf '缺少工具: %s\n' "$path"; exit 1; }
  done
  "$HOST_DIR/bin/arm-linux-gnueabi-g++" --version
  for header in neaacdec.h opus/opus.h dbus-1.0/dbus/dbus.h; do
    test -r "$SYS/include/$header" || { printf '缺少头文件: %s\n' "$header"; exit 1; }
  done
  test -d "$SYS/include/qt5" || { echo '缺少 Qt5 头文件'; exit 1; }
  for lib in sdk_player sdk_base asound faad opus crypto bluetooth dbus-1 Qt5Widgets Qt5Network Qt5Gui Qt5Core; do
    test -r "$SYS/lib/lib$lib.so" || test -r "$SYS/lib/lib$lib.a" || {
      printf '缺少开发库: %s\n' "$lib"; exit 1;
    }
  done
  for path in "$SYS/lib/libfaad.so.2" "$SYS/lib/libopus.so.0" \
    "$HOST_DIR/arm-buildroot-linux-gnueabi/sysroot/lib/libudev.so.1"; do
    test -r "$path" || { printf '缺少运行库: %s\n' "$path"; exit 1; }
  done
  echo '依赖文件检查通过'
)
```

TEST PLUS defconfig 已启用 FAAD2、Opus、Qt 和厂商媒体组件；旧 SDK 不能只依赖以前残留的 staging 文件。上述检查通过只表示这些文件存在，实际编译还会检查头文件兼容性和链接依赖。细节见 [无线构建记录](../../wireless.md#构建)。

## 5. 编译固定版本接收端

确认依赖检查通过后执行。构建目录创建在差异包下，便于保留输出：

```sh
app="$PKG/overlay/buildroot/buildroot-201902/board/m238hvn03-lvds"
work=$(mktemp -d "$PKG/wireless-build.XXXXXX")
git clone https://github.com/UnmetDecade/AllPlay.git "$work/src"
git -C "$work/src" checkout --detach 9086b0d52c22e3cde3ff8e80872d9fba4590fb71
bash "$app/wireless/build.sh" "$work/src" "$work/out"
export T113_WIRELESS_BUILD="$work/out"
```

成功后应保留整个 `$T113_WIRELESS_BUILD`，其中至少包含：

- `t113-wireless`：接收程序。
- `m3_test`：专用演示 rootfs 要安装的协议自检程序。
- `runtime-lib/libfaad.so.2`、`runtime-lib/libopus.so.0`：接收端音频运行库。

在同一终端继续开发普通 SDK 镜像时，可执行：

```sh
cd "$SDK"
./build.sh
./build.sh pack
```

SDK 的 post-build 脚本通过 `T113_WIRELESS_BUILD` 安装接收程序和运行库。应确认构建日志实际执行了该脚本，并检查 SDK 暂存 rootfs 的 `usr/bin/t113-wireless`、`usr/lib/libfaad.so.2` 和 `usr/lib/libopus.so.0`。若缓存跳过安装，按包内 `README.md` 的“接收程序构建与系统集成”显式安装，再生成 rootfs 和打包。产物位置以 SDK 打包日志为准；该开发镜像不等于公开 R6-DEMO。

## 6. 待补齐：R6 演示 rootfs 与整机打包

历史 R6 使用 `scripts/build_test_rootfs.sh` 组装演示 rootfs。它要求以下输入，目前公开教程尚不能从全新底包确认前两项的取得路径：

| 输入 | 要求 |
|---|---|
| `CLEAN_ROOT` | 干净 SDK rootfs，包含 `bin/busybox`；不能来自运行板导出，也不能保留 R5 的 `/etc/t113-test-mode` |
| `MKFS_UBIFS` | 与该 NAND 参数匹配、可执行的 `mkfs.ubifs` |
| `NEW_OUTPUT` | 尚不存在的输出目录 |
| `T113_WIRELESS_BUILD` | 上一步的完整输出，包含 `m3_test` 和音频运行库 |

已有这些输入的开发者，在隔离 Linux 构建环境中设置绝对路径后，历史调用方式如下；缺少输入时不要直接照抄执行：

```sh
sudo env HOST_DIR="$HOST_DIR" MKFS_UBIFS="$MKFS_UBIFS" \
  T113_SOURCE_REVISION=9cb64b6c3a19fd1b0ec16626176d36d385e70db5 \
  T113_TEST_VARIANT=R6-DEMO \
  bash "$PKG/scripts/build_test_rootfs.sh" "$CLEAN_ROOT" "$NEW_OUTPUT" "$T113_WIRELESS_BUILD"
```

此调用只适用于未修改的固定源码；修改后要记录自己的准确源码提交。成功时只得到 `$NEW_OUTPUT/rootfs.ubifs`，还不能烧录成完整系统。

后续历史流程复用 R4/R5 的 boot0、U-Boot、内核、设备树、分区表和打包配置，再生成 IMAGEWTY 整机镜像。公开差异包未提供该套 `pack_out` 的独立获取、重建和逐项校验流程，因此完整 R6 重建在这里仍有缺口。详见 [R6 构建记录](../../demo-r6.md#构建)。

## 7. 从哪里修改

以下路径相对 `$PKG`：

| 修改目标 | 路径 |
|---|---|
| 板级引脚与显示时序 | `overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts` |
| DSI 面板启动 | `overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/lcd/testplus_lt9611.c` |
| LT9611 寄存器配置 | `overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/lt9611ctl.c` |
| Qt 页面 | 同一应用目录下的 `cockpit/drive.cpp` |
| 无线、解码与音频 | 同一应用目录下的 `wireless/` |
| 启动流程 | 同一应用目录下的 `rootfs-overlay/etc/init.d/` |

源码也可在 [R6 固定提交](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/9cb64b6c3a19fd1b0ec16626176d36d385e70db5) 浏览。文档更新不会改变已有镜像的构建提交。

修改后为自己的镜像生成校验值，分别记录写入、启动、显示、手机与音频验证。真实设备身份始终在板端本地独立配置，不加入开发差异包或公开镜像。
