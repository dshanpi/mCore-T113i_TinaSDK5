# D320 R4 编译应用、内核和整机镜像

本页针对 **TEST PLUS V1.1 + D320FPC2403、512 MiB 内存、W25N02KV 256 MiB SPI NAND**。先完成[开发入门](development.md)，在同一台 Ubuntu x86_64 主机的 Bash 终端操作。这里生成自定义调试镜像，不会自动烧录。

**只查屏参可做第 1 步的独立练习。有配套工具链和开发库可继续编译应用。** 走完整机流程还需要指定的 R6 基线镜像和干净 rootfs 种子。二者均未包含在差异 SDK 中。没有这两份文件时请先完成第 2 步，保留应用产物，向维护者核对第 3 步的输入。

R4 实际复用了 R3 的内核及同批模块，重新编译了 DTB，并与更新的三项应用组装。下面给出用当前差异源码**重新编译一套匹配产物**的步骤，方便改变屏参、界面或驱动。维护者已完成 R4 的分步组装及实板短测，尚未验证仅凭论坛新下载的底包就能复现全部构建。

## 1. 准备目录和工具

如果打开了新终端，按实际位置调整前三行。`SRC` 是含 `overlay/`、`profiles/` 的差异源码根目录，`SDK` 是已准备好工具的完整 Tina5 工作副本。使用普通用户，以下每个命令块应成功后再继续。

```bash
export LAB="$HOME/t113-d320-lab"
export SRC="$LAB/mCore-T113i_TinaSDK5"
export SDK="$HOME/T113-SDK/T113-tina5v1.2-sdk"
export HOST_DIR="$SDK/out/t113_i/dshanpi_mcorew/buildroot/buildroot/host"
export ALLPLAY_SRC="$LAB/AllPlay"
export OUT="$LAB/run-01"
export APPS="$OUT/apps"
export WORK="$OUT/kernel-build"
export ROOTFS="$OUT/carplay-rootfs"
export PACK="$OUT/carplay-pack"
mkdir "$OUT"
```

`OUT` 必须位于源码和 SDK 外部，路径不含空格。重复构建可把 `run-01` 改为 `run-02`，再执行从 `export OUT` 起的命令。不要提前创建 `apps` 等子目录，脚本会拒绝已有输出目录。

安装主机依赖的示例命令如下。若系统已准备好，可直接检查工具。

```bash
sudo apt-get update
sudo apt-get install build-essential git python3 bc bison flex libssl-dev \
  libncurses-dev libelf-dev zlib1g-dev tar bzip2 sudo binutils kmod device-tree-compiler
```

### 练习 · 没有整机打包材料也能检查屏参

只想核对或实验屏幕参数时，完成上方的目录准备和主机依赖安装即可走这条路线。需要 Tina5 的 Linux Git 项目和差异源码，**不需要 R6 镜像、根文件系统、手机或 ARM 工具链**。这里使用主机的 `gcc` 预处理 DTS，再用 `dtc` 编译。命令只在新建的 `$OUT/dtb-check` 中输出结果，不会写入开发板。

```bash
(
  set -euo pipefail
  K="$OUT/dtb-check"
  mkdir "$K"
  git -C "$SDK/kernel/linux-5.4" archive b48025609328be3d67e112bdb630ef7128ddfec0 \
    arch/arm/boot/dts scripts/dtc/include-prefixes include/dt-bindings | tar -xf - -C "$K"
  cp -a "$SRC/overlay/kernel/linux-5.4/." "$K/"
  BOARD="$SRC/overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4"
  gcc -E -nostdinc -I"$K/arch/arm/boot/dts" -I"$K/scripts/dtc/include-prefixes" \
    -undef -D__DTS__ -x assembler-with-cpp "$BOARD/board.dts" > "$K/board.dts"
  dtc -@ -p 2048 -O dtb -o "$K/check.dtb" -b 0 -i "$K/arch/arm/boot/dts" \
    -i "$K/scripts/dtc/include-prefixes" "$K/board.dts" 2>"$K/dtc.log" || {
      tail -n 20 "$K/dtc.log"
      exit 1
    }
  node=/soc@3000000/lcd0@5461000
  fdtget -t s "$K/check.dtb" "$node" lcd_driver_name
  for key in lcd_x lcd_y lcd_dclk_freq lcd_ht lcd_hbp lcd_hspw lcd_vt lcd_vbp lcd_vspw; do
    printf '%s ' "$key"
    fdtget -t u "$K/check.dtb" "$node" "$key"
  done
)
```

未改动的 R4 应打印 `d320fpc2403`，属性依次为 `1024 768 50 1076 28 8 796 22 2`。如需再试，换一个新的输出目录。检查 `dtc.log` 里的警告，尤其关注自己修改的节点。

这条练习已在配套 Ubuntu 环境用 DTC 1.5.0 执行，原始参数生成的 DTB 与 R4 打包使用的文件 SHA-256 相同，均为 `ae1a723b6af04698c1099d79686d0bd28f38d2f83626d82b2fb2f1408d9bfe86`。其他编译器版本可能改变文件布局。正式打包仍按第 4 步使用内核自带的 DTC。改了参数后请先检查读回的值，单独的 `check.dtb` 不能当作整机镜像。

### 编译应用前检查交叉工具链

```bash
(
  set -eu
  for tool in arm-linux-gnueabi-gcc arm-linux-gnueabi-g++ arm-linux-gnueabi-ar qmake; do
    test -x "$HOST_DIR/bin/$tool" || { echo "Missing $HOST_DIR/bin/$tool"; exit 1; }
  done
  "$HOST_DIR/bin/arm-linux-gnueabi-g++" -dumpmachine
  "$HOST_DIR/bin/qmake" -query QT_VERSION
)
```

目标应为 ARM，Qt 版本应为 5.x。若工具缺失，回到[基础系统准备](development.md)检查板型、Buildroot 构建和 `host` 路径。主机系统自带的 qmake 和 x86 库不适用于这些 ARM 程序。

## 2. 编译 Qt 和无线程序

首次使用时获取 [AllPlay](https://github.com/UnmetDecade/AllPlay) 的固定版本。已有此目录时跳过克隆，在独立副本上核对提交。编译脚本从指定提交归档源码，忽略 AllPlay 工作区里临时改过的文件。

```bash
git clone https://github.com/UnmetDecade/AllPlay.git "$ALLPLAY_SRC"
git -C "$ALLPLAY_SRC" checkout --detach 9086b0d52c22e3cde3ff8e80872d9fba4590fb71
```

```bash
JOBS=2 bash "$SRC/profiles/d320-carplay/build-apps.sh" "$SRC" "$APPS"
```

成功后会显示 `Build completed` 和 `app-paths.env` 路径。检查实际参与编译的源码和输出。

```bash
(
  set -eu
  cd "$APPS"
  sha256sum -c source-SHA256SUMS
  sha256sum -c app-SHA256SUMS
  readelf -h qt/m238-drive | grep -E 'Class:|Machine:'
)
```

校验应均为 `OK`，应用应为 ELF32、ARM。若按上一页改了标题，执行 `grep -n 'D320 LAB' "$APPS/adapter/cockpit/drive.cpp"` 应能找到修改。

| 产物或日志 | 用途 |
|---|---|
| `qt/m238-drive`、`qt-build.log` | 启动界面和触摸转发 |
| `wireless/t113-wireless`、`wireless-build.log` | 无线接收端，配套音频库在 `wireless/runtime-lib/` |
| `discover/t113-discover`、`discover-build.log` | 蓝牙发现和配对服务 |
| `app-paths.env` | 给后面的 rootfs 脚本传入以上三个程序和运行库目录 |

本教程已在现有 Ubuntu 构建环境的临时副本中改过标题，完成三项应用的交叉编译。源码清单、应用清单均校验通过，三个文件均为 ARM ELF32。这次练习未将改名后的程序写入实板。

出现 `Missing sysroot header` 或 `Missing sysroot link library` 时，在 `$HOST_DIR/arm-buildroot-linux-gnueabi/sysroot/usr` 核查具体缺失的 ARM 开发包。依赖包括 Qt5、D-Bus、BlueZ、OpenSSL、ALSA、FAAD2、Opus 和厂商 `sdk_player`、`sdk_base`。工具链可运行不代表这些库齐全。

## 3. 校验整机打包输入

在主机上用 `mkdir -p "$LAB/inputs"` 建立输入目录。第一份文件可从 [HDMI R6-DEMO 的 Release](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/hdmi-r6-demo-20261214) 获取，**只作为打包基线，不能直接刷给 D320**。第二份干净 tar 尚未公开，请向维护者索取。将两份文件放到 `$LAB/inputs/`。即使已有 R4 的整机 IMG，也不能把它传给固定 R6 基线参数。不要从已配对或写入身份资料的开发板反向导出根文件系统。

| 文件 | 作用 |
|---|---|
| [T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/hdmi-r6-demo-20261214/T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img) | 保留已验证的 boot0、U-Boot 本体、UART0 环境和 NAND 布局。显示用本次新 DTB |
| `r6b-demo-rootfs-audit.tar` | 固定的干净文件系统，包含无线、音频、自启等服务及 Qt 资源 |

```bash
export BASE="$LAB/inputs/T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img"
export SEED="$LAB/inputs/r6b-demo-rootfs-audit.tar"
export CROSS="$SDK/out/toolchain/gcc-linaro-5.3.1-2016.05-x86_64_arm-linux-gnueabi/bin/arm-linux-gnueabi-"
(
  set -eu
  echo "2f3d07d7ccc882d3dc64ff09e4f46655ef004eb4cd199e99ddc1182643d1d169  $BASE" | sha256sum -c -
  echo "82dd30fc998c416febc99079bcb48683e3d42d9e58b376571ebea53812046db6  $SEED" | sha256sum -c -
  git -C "$SDK/kernel/linux-5.4" cat-file -e 'b48025609328be3d67e112bdb630ef7128ddfec0^{commit}'
  test -x "$SDK/build/bin/mkfs.ubifs"
  test -x "${CROSS}gcc"
  test -x "${CROSS}strip"
  echo "Inputs OK"
)
```

需看到两项 `OK` 和 `Inputs OK`。脚本还会检查 `$SDK/tools/pack/pctools/linux/` 下的 `android/mkbootimg`、`eDragonEx/dragon`、`openssl/dragonsecboot`。哈希不一致时换回匹配文件，不能通过修改校验值绕过检查。

## 4. 编译内核、模块和 DTB

```bash
JOBS=2 bash "$SRC/profiles/d320-test/build-image.sh" \
  "$SDK" "$WORK" "$BASE" "$SEED"
```

该脚本在新目录从固定 Linux 5.4 提交展开源码，覆盖 `$SRC/overlay/kernel/linux-5.4`，读取板级 `config-5.4` 和 `board.dts`，编译内核、模块及设备树。制作测试 rootfs 时会使用 sudo 恢复文件属主。完成后检查 `$WORK/artifacts/` 下的 `kernel.log`、`dtc.log`、`zImage` 和 `sunxi.dtb`。

**此步的 `pack-d320-r1/` 是色条与触摸诊断包。** 脚本沿用 R1 输出名称，诊断配置会停用无线和车机自启。要运行车机，请继续执行第 5、6 步。

用 `fdtget` 读取实际 DTB，确认编译的内容与改动一致。

```bash
(
  set -eu
  dtb="$WORK/artifacts/sunxi.dtb"
  node=/soc@3000000/lcd0@5461000
  fdtget -t s "$dtb" "$node" lcd_driver_name
  for key in lcd_x lcd_y lcd_dclk_freq lcd_ht lcd_hbp lcd_hspw lcd_vt lcd_vbp lcd_vspw; do
    printf '%s ' "$key"
    fdtget -t u "$dtb" "$node" "$key"
  done
  cat "$WORK/kernel-out/include/config/kernel.release"
)
```

原始 R4 对应 `d320fpc2403`、`1024 768 50 1076 28 8 796 22 2`，内核为 `5.4.61`。若读到 `1050`，先查是否误用了旧 DTB 或未修改 `$SRC/overlay` 内的设备树。自定义时序则对照自己的预期值。

## 5. 组装车机 rootfs

从自己刚编译的应用目录载入变量。以下以只改标题、仍沿用 R4 屏参为例。若修改时序，请同步更新说明；`T113_DISPLAY_TIMING` 只写版本文字，无法修改硬件。用自定义名称区分自己的构建，保留源码快照及应用清单。

```bash
(
  set -eu
  source "$APPS/app-paths.env"
  sudo env \
    MKFS_UBIFS="$SDK/build/bin/mkfs.ubifs" \
    KERNEL_OUT="$WORK/kernel-out" \
    MODULE_STRIP="${CROSS}strip" \
    DRIVE_BINARY="$DRIVE_BINARY" \
    RECEIVER_BINARY="$RECEIVER_BINARY" \
    DISCOVER_BINARY="$DISCOVER_BINARY" \
    RUNTIME_LIB_DIR="$RUNTIME_LIB_DIR" \
    T113_RELEASE_NAME=D320-LAB-01 \
    T113_DISPLAY_TIMING='50 MHz / (1076 x 796), nominal 58.377 Hz' \
    T113_SOURCE_REVISION='local build, see source-snapshot.json and source-SHA256SUMS' \
    bash "$SRC/profiles/d320-carplay/build-rootfs.sh" "$SEED" "$ROOTFS"
)
```

检查 `$ROOTFS/rootfs.ubifs`、`module-install.json`、`application-install.json` 和 `runtime-libraries.json`。脚本会安装本次内核编译出的模块、三项 ARM 程序和两项运行库。模块版本不匹配或没有显式指定新发现程序时应停止，避免沿用旧种子里的组件。更换壁纸或字体时还要修改打包步骤，当前脚本沿用种子内 `/usr/share/m238-drive` 的资源。

## 6. 制作整机 IMG 并复核

```bash
python3 "$SRC/profiles/d320-test/pack-image.py" \
  --base-image "$BASE" --sdk "$SDK" --output-dir "$PACK" \
  --image-name T113i_TEST_PLUS_D320_LAB_01.img \
  --kernel "$WORK/artifacts/zImage" \
  --kernel-dtb "$WORK/artifacts/sunxi.dtb" \
  --uboot-dtb "$WORK/artifacts/sunxi.dtb" \
  --rootfs "$ROOTFS/rootfs.ubifs" \
  --vmlinux "$WORK/kernel-out/vmlinux"
```

```bash
(
  set -eu
  cd "$PACK"
  sha256sum -c SHA256SUMS
  python3 - "$WORK/artifacts/sunxi.dtb" <<'PY'
import hashlib, json, sys
with open("pack-verification.json") as f:
    report = json.load(f)
with open(sys.argv[1], "rb") as f:
    sha = hashlib.sha256(f.read()).hexdigest()
for key in ("protected_boot_storage_components_unchanged", "checksums_passed"):
    if report[key] is not True:
        raise SystemExit(key)
for key in ("kernel_dtb", "uboot_dtb"):
    if report["inputs"][key]["sha256"] != sha:
        raise SystemExit("Wrong " + key)
print("Pack and both DTBs OK")
PY
)
```

看到 `Pack and both DTBs OK` 后，整机文件为 `$PACK/T113i_TEST_PLUS_D320_LAB_01.img`。此处检查容器、关键引导组件与两处 DTB，不包含内容隐私审查、写入或硬件验收。分区和 UBIFS 参数仅适用于本页指定的 NAND 布局。

如需上板，请按[烧录安装](install.md)核实目标并备份，使用**本次新镜像**及其校验值。启动后在**板端串口**执行下面两条命令。

```sh
cat /etc/t113-test-release
sha256sum /usr/bin/m238-drive
```

应看到 `D320-LAB-01`，Qt 程序哈希应等于主机上 `sha256sum "$APPS/qt/m238-drive"` 的输出。若做了标题修改，返回首页检查 `D320 LAB`。继续按[开机检查](quickstart.md)和[问题定位](troubleshooting.md)逐项验证。保留自己的构建记录，不要用[原版 R4 实测结果](validation.md)代替新镜像的验收。
