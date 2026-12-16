# D320 R4 开发入门：找到源码，改出第一处界面变化

本页适用于 **mCore-T113iW + TEST PLUS V1.1 + J9 上的 D320FPC2403 触摸屏**，512 MiB 内存、W25N02KV 256 MiB SPI NAND。用 Ubuntu 20.04 x86_64 主机的 Bash 操作，板端串口留到烧录后使用。

第一次建议只把首页的 `Dshan Drive` 改成 `D320 LAB`。这样能直接在屏上确认刷入的是否为自己的程序。想改显示时序或触摸方向，也先把 R4 的原始参数记下来。

| 手头的材料 | 可以做到哪一步 |
|---|---|
| 只有电脑和网络 | 获取固定源码、核对设备树、阅读和修改界面 |
| 有完整 Tina5 底包工作副本 | 检查组件版本、[单独编译并读回屏幕设备树](build.md)、准备构建环境 |
| 有配套 Buildroot 工具链和开发库 | 交叉编译 Qt、无线接收端及蓝牙发现服务 |
| 另有指定 R6 镜像、干净 rootfs 种子和匹配的 SDK 打包工具 | 按[编译与打包](build.md)制作自己的调试镜像 |

R4 尚无公开配套 Release。公开仓库没有包含下页要求的全部构建输入。阅读和开发显示代码无需手机，也不需要提供任何认证资料。

## 1. 取得 R4 对应的差异源码

在 Linux 文件系统中选择一个新目录，路径避免空格。两种来源**任选一种**，都使用同一组变量。以下命令请在同一 Bash 终端分段执行，失败时先解决当前错误。

```bash
export LAB="$HOME/t113-d320-lab"
export SRC="$LAB/mCore-T113i_TinaSDK5"
export REV=a2e811efe6c1f811a265682213094e34eb1e22fd
mkdir -p "$LAB"
cd "$LAB"
```

### 方式 A · 从 GitHub 获取

```bash
git clone --single-branch --branch feature/d320-mipi-display \
  https://github.com/dshanpi/mCore-T113i_TinaSDK5.git "$SRC"
git -C "$SRC" switch -c my-d320 "$REV"
git -C "$SRC" rev-parse HEAD
```

应打印完整的 `a2e811ef…` 提交。[R4 固定源码](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/a2e811efe6c1f811a265682213094e34eb1e22fd)中的根 README 保留了 R1 诊断固件的说明。开发车机请读 `profiles/d320-carplay/`，并以实际 `board.dts` 为准。后续文档提交不会更改 R4 的构建版本。

### 方式 B · 已收到 R4 配套压缩包

将[配套差异 SDK](downloads.md)原文件放在 `$LAB`。保持压缩包内的执行权限和符号链接，请直接在 Ubuntu 解压。下面这段会先检查哈希，失败不会继续解压。

```bash
(
  set -eu
  cd "$LAB"
  test ! -e "$SRC"
  pkg=T113i_D320_CarPlay_R4_Differential_SDK.tar.gz
  echo "b7cd9fef09a7a90facc9b823af5087fdc91a5f5ef99e181669ca7f2cdc45cb63  $pkg" | sha256sum -c -
  tar -xzf "$pkg"
  python3 - "$SRC/SDK-PAIRING.json" "$REV" <<'PY'
import json, sys
with open(sys.argv[1]) as f:
    p = json.load(f)
if p["source_commit"] != sys.argv[2]:
    raise SystemExit("Wrong SDK revision")
print(p["image_file"], p["image_sha256"])
PY
)
```

输出镜像名应为 `T113i_TEST_PLUS_D320_CarPlay_R4.img`。对照[版本与下载](downloads.md)中的镜像校验值。配套包多了一份 `SDK-PAIRING.json`，Git 路线无此文件。

### 两种方式都要检查

```bash
(
  set -eu
  cd "$SRC/overlay"
  sha256sum --quiet -c ../meta/overlay.sha256
  test "$(readlink device/config/chips/t113_i/configs/dshanpi_mcorew/board.dts)" = linux-5.4/board.dts
  echo "R4 overlay OK"
)
```

应看到 `R4 overlay OK`。原始包有 274 个普通文件和 1 个符号链接。若出现校验失败，先确认目录干净且没有自动转换换行。修改代码后，原清单仍然描述原版文件。

## 2. 准备 Tina5 底包并比对组件

从[百问网论坛](https://forums.100ask.net/t/topic/7393)取得 Tina5 T113 SDK，按底包说明在 Linux 下展开并保留 `.repo` 和各项目的 Git 元数据。目标为 `t113_i / dshanpi_mcorew / linux-5.4 / buildroot`，不要叠加论坛里其他型号的板级补丁。

把 `SDK` 改成**可用于开发的独立工作副本**。不要填原始备份、差异仓库或正在维护其他产品的 SDK。先做以下只读检查。

```bash
export SDK="$HOME/T113-SDK/T113-tina5v1.2-sdk"
python3 - "$SDK" "$SRC/meta/source-manifest.xml" <<'PY'
from pathlib import Path
import subprocess, sys, xml.etree.ElementTree as ET
sdk = Path(sys.argv[1]).resolve()
if not (sdk/".repo").is_dir() or not (sdk/"build.sh").exists():
    raise SystemExit("Check SDK path, .repo and build.sh")
projects = ET.parse(sys.argv[2]).findall("project")
bad = 0
for p in projects:
    path, ref = p.attrib["path"], p.attrib["revision"]
    root = sdk/path
    def git(*args):
        return subprocess.check_output(["git", "-C", str(root), *args],
                                       text=True, stderr=subprocess.DEVNULL).strip()
    try:
        if Path(git("rev-parse", "--show-toplevel")).resolve() != root.resolve():
            raise ValueError("not a project root")
        head = git("rev-parse", "HEAD")
        if head != ref or git("status", "--porcelain", "--untracked-files=no"):
            print("CHECK", path, "expected", ref, "actual", head)
            bad += 1
    except (subprocess.CalledProcessError, ValueError):
        print("MISSING", path)
        bad += 1
print(len(projects), "projects,", bad, "to review")
sys.exit(1 if bad or len(projects) != 122 else 0)
PY
```

预期 `122 projects, 0 to review`。`MISSING` 表示目录或 Git 元数据不完整。`CHECK` 表示提交不同或有已跟踪文件改动，用 `git -C "$SDK/对应路径" status --short` 检查后再决定如何处理。检查不包含未跟踪文件，也不证明已经具备工具链。论坛底包与 R4 的全部版本关系尚未在全新环境完成复现。

## 3. 选择差异的应用方式

**已有配套编译环境**时，可以直接在 `$SRC/overlay` 修改并使用[隔离构建流程](build.md)。该流程按固定的 Linux 提交另外展开源码，再叠加内核差异。应用也从 `$SRC` 读取。只改 `$SDK/kernel` 下的工作文件不会进入这条流程。

**需要在 Tina SDK 内准备板型或构建依赖**时，在上一步确认可以覆盖的工作副本执行下列命令。它会替换同路径文件，请先检查并备份自己的改动。使用未修改的 R4 差异包完成这一步。

```bash
"$SRC/scripts/apply_overlay.sh" "$SDK"
```

看到 `overlay 校验通过。` 后，`$SDK/device/config/chips/t113_i/configs/dshanpi_mcorew/` 应已包含板级配置。若要再次检查，运行 `"$SRC/scripts/verify_overlay.sh" "$SDK"`。不要重复执行历史 `patches/series`。板型配置仍使用 `sun8iw20p1_testplus_hdmi_defconfig` 这个历史名称，实际屏幕接口由 D320 的设备树和内核驱动决定。

如需准备基础编译环境，在**已应用差异的 SDK 工作副本**按底包要求配置主机依赖，再执行以下 Tina 命令。这里编译基础系统，不能把默认输出直接当作 R4 演示镜像。

```bash
(
  set -e
  cd "$SDK"
  ./build.sh autoconfig -o buildroot -i t113_i -b dshanpi_mcorew -n default -k linux-5.4
  ./build.sh bootloader
  ./build.sh
)
```

完成后按下一页检查 Buildroot 的 `host`、交叉工具链和媒体库。若缺少厂商库或编译失败，先解决底包构建问题。仅修改 Qt 且已有配套工具链，可以跳过上面的基础系统编译。

## 4. 动手改第一处界面

下面所有路径均以 `$SRC` 为起点。应用目录保留了历史名 `m238hvn03-lvds`。修改的是下一页脚本实际会复制的应用源码。

```bash
export APP="$SRC/overlay/buildroot/buildroot-201902/board/m238hvn03-lvds"
grep -n 'Dshan Drive' "$APP/cockpit/drive.cpp"
```

在编辑器里找到绘制首页标题的这一行，只替换带引号的标题。下面是修改后的写法。

```cpp
label(p,{165,42,320,72},"D320 LAB",36,Qt::white,Qt::AlignLeft,true);
```

保存后用 `grep -n 'D320 LAB' "$APP/cockpit/drive.cpp"` 检查。完成下一页的应用编译及打包后，烧录自己的镜像，回到 Qt 首页查看左上角。若仍是旧标题，先核对应用构建目录的 `adapter/cockpit/drive.cpp`，再比对新程序与板端 `/usr/bin/m238-drive` 的 SHA-256。只改源码不会更新已经烧录的板。

## 5. 修改屏参、触摸或视频时先找哪份文件

```bash
export BOARD="$SRC/overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4"
export DISP="$SRC/overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp"
grep -A 38 '^&lcd0 {' "$BOARD/board.dts"
grep -A 19 'ctp@5d {' "$BOARD/board.dts"
grep -E '^CONFIG_(LCD_SUPPORT_D320FPC2403|TOUCHSCREEN_GT9XXNEW_TS)=' "$BOARD/config-5.4"
```

| 想调整的内容 | 修改位置与检查点 |
|---|---|
| 显示时序 | `$BOARD/board.dts` 的 `&lcd0`，保留 `lcd_if=4`、`lcd_dsi_lane=4`、`lcd_dsi_format=0`、`lcd_dsi_if=0` 对应原生四通道 RGB888 视频模式 |
| 屏幕复位及初始化 | `$DISP/lcd/d320fpc2403.c` 的 `lcd_power_on`、`lcm_initialization_setting`、`lcd_panel_init`。注册在 `lcd/panels.c`，检查 `lcd/Kconfig`、`Makefile` 和 `CONFIG_LCD_SUPPORT_D320FPC2403=y` |
| 触摸方向 | `$BOARD/board.dts` 的 `&twi2 → ctp@5d`。R4 的 `ctp_exchange_x_y_flag`、`ctp_revert_x_flag`、`ctp_revert_y_flag` 均为 0。先核对原始触点，再逐一改轴交换或反向。确认 `CONFIG_TOUCHSCREEN_GT9XXNEW_TS=y` |
| 时钟及消隐包 | `$DISP/de/lowlevel_v2x/de_dsi.c`。T113 对应的 TCON 实现为同目录 `de_lcd_sun50iw10.c` |
| 视频与断开重连 | `$APP/projection-output.h`、`$APP/wireless/receiver.cpp`、`$APP/wireless/receiver-lifecycle.h` 及 `$APP/wireless/discover.c` |

R4 的 `lcd_hbp=28` 含 8 个同步像素，实际后沿为 20，前沿为 `1076 − 1024 − 28 = 24`。同理，`lcd_vbp=22` 含 2 行同步，实际后沿为 20 行，前沿为 6 行。`50 000 000 ÷ 1076 ÷ 796 ≈ 58.377 Hz` 是屏幕名义刷新率。R3 在相同像素时钟、行总长 1050 时曾出现灰屏，详见[实测记录](validation.md)。不要将厂家 HSW=2 直接写入该非突发模式驱动，RGB888 同步包长度按 `3 × HSW − 10` 计算，结果会下溢。

修改驱动需要重新编译内核，修改设备树至少需要重新编译 DTB。两种情况都要把最终 DTB 同时用于 Linux 和 U-Boot 打包入口。下一步进入[编译应用、内核与整机镜像](build.md)。
