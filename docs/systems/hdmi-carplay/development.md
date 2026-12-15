# 开发 HDMI / CarPlay 系统

本教程面向 R6-DEMO 的对应源码。开发基础由 **匹配的 Tina 基础 SDK＋R6 差异包**组成。差异包可用于查看和继续修改本版设备树、驱动与应用，但不是完整厂商 SDK。

## 1. 取得同版本材料

在 [R6 下载页](downloads.md) 下载镜像、`T113i_HDMI_R6_DEMO_sdk-diff.tar.gz` 和校验文件。版本关系如下：

| 项目 | R6 固定值 |
|---|---|
| Release | `hdmi-r6-demo-20261214` |
| 镜像构建源码 | `9cb64b6c3a19fd1b0ec16626176d36d385e70db5` |
| SDK 目标 | `t113_i / dshanpi_mcorew / linux-5.4 / buildroot` |
| Buildroot defconfig | `sun8iw20p1_testplus_hdmi_defconfig` |
| AllPlay 接收端上游 | `9086b0d52c22e3cde3ff8e80872d9fba4590fb71` |

基础 SDK 从 [Tina5 T113 SDK 资料页](https://forums.100ask.net/t/topic/7393) 的基础源码入口取得。该页另一份 **T113s3-Pro 扩展补丁**属于不同板型，不要叠加到当前 TEST PLUS 目标。

解压后先阅读包内 `GETTING_STARTED.md` 和 `SDK-PAIRING.json`，按 `meta/source-manifest.xml` 核对基础 SDK 的组件提交。论坛下载地址不能代替精确基线；当前发布任务没有把该入口的压缩包逐组件与清单比对，也尚未完成全新 SDK 从零全量重建及镜像逐字节复现验证。

## 2. 应用差异并编译基础系统

在 Linux 主机上操作，为目标 SDK 保留一份原始副本。先查看并解压差异包：

```sh
tar -tzf T113i_HDMI_R6_DEMO_sdk-diff.tar.gz | head
mkdir r6-sdk-diff
tar -xzf T113i_HDMI_R6_DEMO_sdk-diff.tar.gz -C r6-sdk-diff
```

进入解压结果中包含 `scripts/apply_overlay.sh` 的目录，核对包内配套说明后执行：

```sh
./scripts/apply_overlay.sh /path/to/T113-tina5v1.2-sdk
cd /path/to/T113-tina5v1.2-sdk
./build.sh autoconfig -o buildroot -i t113_i -b dshanpi_mcorew -n default -k linux-5.4
./build.sh bootloader
./build.sh
./build.sh pack
```

`/path/to/T113-tina5v1.2-sdk` 是需要替换的示例路径，目录名不证明 SDK 版本正确。覆盖脚本要求目标有 `.repo` 和 `build.sh`，会替换同路径文件并校验文件哈希和符号链接。包内 `patches/series` 是旧 LVDS 重放序列，不要在当前 HDMI overlay 上再次应用。

以上构建基础系统。完整 R6 无线演示还需要接收程序、运行库和专用 rootfs 组装，不能把基础 `build.sh pack` 的产物直接当成已复现的公开 R6 镜像。

## 3. 构建固定版本接收端

SDK 必须先准备好工具链、厂商媒体库，以及 FAAD2 和 Opus 开发文件。以下命令从解压差异包的源码根目录执行，将 `SDK` 改为实际路径：

```sh
export SDK=/path/to/T113-tina5v1.2-sdk
export HOST_DIR="$SDK/out/t113_i/dshanpi_mcorew/buildroot/buildroot/host"
app=overlay/buildroot/buildroot-201902/board/m238hvn03-lvds
work=$(mktemp -d)
git clone https://github.com/UnmetDecade/AllPlay.git "$work/src"
git -C "$work/src" checkout --detach 9086b0d52c22e3cde3ff8e80872d9fba4590fb71
bash "$app/wireless/build.sh" "$work/src" "$work/out"
export T113_WIRELESS_BUILD="$work/out"
```

构建输出包括 `t113-wireless` 和 `runtime-lib/`。应保留其中 `libfaad.so.2`、`libopus.so.0` 等运行库，不能只复制主程序。SDK post-build 钩子通过 `T113_WIRELESS_BUILD` 安装对应输出；详细依赖见 [无线构建记录](../../wireless.md#构建)。

## 4. 组装 R6 演示 rootfs

历史 R6 使用已准备好的干净 rootfs、工具链和经验证的打包组件。下面三个路径参数需要分别指向干净 SDK rootfs、尚不存在的输出目录和上一步接收端输出；`MKFS_UBIFS` 应指向匹配的 `mkfs.ubifs`：

```sh
export MKFS_UBIFS=/path/to/mkfs.ubifs
export T113_SOURCE_REVISION=9cb64b6c3a19fd1b0ec16626176d36d385e70db5
sudo env HOST_DIR="$HOST_DIR" MKFS_UBIFS="$MKFS_UBIFS" \
  T113_SOURCE_REVISION="$T113_SOURCE_REVISION" T113_TEST_VARIANT=R6-DEMO \
  bash scripts/build_test_rootfs.sh /path/to/clean-rootfs /path/to/new-output "$T113_WIRELESS_BUILD"
```

此命令适用于未修改的固定源码；修改代码后，把 `T113_SOURCE_REVISION` 改为自己的准确提交。干净 rootfs 不能含产品身份、配对数据库、运行日志或 R5 的 `/etc/t113-test-mode`。

脚本产出 UBIFS，仍需使用匹配的打包组件生成 IMAGEWTY 整机镜像，并核对 boot0、U-Boot、内核、设备树和分区表。历史流程与仍缺少的从零复现验证见 [R6 构建记录](../../demo-r6.md#构建)。不要将只生成 UBIFS 或沿用历史打包组件写成全新 SDK 完整复现成功。

## 5. 从哪里修改

以下路径相对差异包源码根目录，程序目录沿用 `m238hvn03-lvds` 名称，实际目标已经是 TEST PLUS HDMI。

| 修改目标 | 路径 |
|---|---|
| 板级引脚与显示时序 | `overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts` |
| DSI 面板启动 | `overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/lcd/testplus_lt9611.c` |
| LT9611 寄存器配置 | `overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/lt9611ctl.c` |
| Qt 页面 | 同一应用目录下的 `cockpit/drive.cpp` |
| 无线、解码与音频 | 同一应用目录下的 `wireless/` |
| 启动流程 | 同一应用目录下的 `rootfs-overlay/etc/init.d/` |

源码也可在 [R6 固定提交](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/9cb64b6c3a19fd1b0ec16626176d36d385e70db5) 浏览。文档后续更新不会改变已有镜像的构建提交。

修改后生成自己的镜像校验值，分别记录写入、启动、显示、手机与音频验证。真实设备身份始终在板端本地独立配置，不加入开发差异包或公开镜像。
