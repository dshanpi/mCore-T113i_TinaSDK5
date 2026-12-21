# KVM Display R2 开发与重建

本页面向 **mCore-T113iW、TEST PLUS V1.1、D320、W25N02KV 256 MiB SPI NAND**。在 Linux 开发机操作，先重建到全新的输出目录，不直接改动原 SDK 和正在运行的设备。

## 1. 固定输入

1. 从[R2 下载页](downloads.md)取得 `T113i_D320_KVM_Display_R2_SDK.tar.gz`、`release.json` 和 `SHA256SUMS`，按下载页说明先验摘要。开发分支为 [kvm-display](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/kvm-display)，本次镜像来自清单中的 `source_commit`。
2. 准备[百问网 Tina5 T113-i 基础 SDK](https://forums.100ask.net/t/topic/7393)，使用 v1.2 对应的组件版本。论坛下载包与本次构建副本尚未全量比对。切勿叠加其他 T113 板型的扩展补丁。差异包需要已构建的 Buildroot host 和 staging、GCC 7.3 交叉工具链、媒体库、`mkfs.ubifs` 与全志 `dragon` 工具。
3. 在 x86_64 Linux 上准备至少 2 GiB 可用空间，使用 Linux 原生文件系统和 GNU tar。准备 32 位兼容库、Bash、Python 3.9 以上、make、GCC/G++、binutils、sha256sum 和 fakeroot。完整依赖和独立应用的编译方法见包内 `GETTING_STARTED.md`。

```sh
tar xzf T113i_D320_KVM_Display_R2_SDK.tar.gz
cd T113i_D320_KVM_Display_R2_SDK
cat SDK-PAIRING.json
sha256sum meta/source-manifest.xml
less GETTING_STARTED.md
```

核对 `SDK-PAIRING.json` 中的 `release_tag`、`source_commit` 和 `image_sha256`，应分别与同版 release.json 的 `tag`、`source_commit` 和 `image.sha256` 一致。组件清单摘要须匹配 `base_sdk.manifest_sha256`。不一致时停下并重新获取配套附件。

## 2. 重建接收镜像

将 `SDK` 换成已准备好的基础目录，首次编译使用不存在的 `out-r2`。若目录已存在，改用新的输出目录，并相应替换下方路径。

```sh
export SDK=/path/to/T113-tina5v1.2-sdk
command -v fakeroot &&
  test -x "$SDK/out/t113_i/dshanpi_mcorew/buildroot/buildroot/host/bin/arm-linux-gnueabi-g++" &&
  sha256sum --quiet -c inputs.sha256 &&
  sha256sum --quiet -c meta/receiver.sha256 &&
  (cd overlay && sha256sum --quiet -c ../meta/overlay.sha256) &&
  bash scripts/build.sh "$PWD/out-r2"
```

脚本成功后检查 `out-r2/pack/T113i_D320_KVM_Display_R2.img`，记录本次产物的摘要，并保留 `out-r2/image-verification.json`。UBIFS 的 UUID 和时间可能使重建摘要与已发布镜像不同。

```sh
sha256sum out-r2/pack/T113i_D320_KVM_Display_R2.img
```

若无法找到交叉编译器，先查 `SDK` 路径和 Buildroot 的 host、staging 是否完成构建。缺少链接库时核对目标架构和媒体库，查看 `out-r2/bin/compile.log`。封装失败时检查 `out-r2/pack/dragon.log`、SDK 打包工具和固定的板级输入。此路线依赖现有 SDK 构建环境，从全新下载的底包开始全量复现仍待验证。

## 3. 离线复测

使用支持用户命名空间的 Linux 系统，安装 bubblewrap 和静态版 QEMU ARM。留在差异 SDK 根目录执行以下命令。

```sh
bash tests/smoke.sh "$PWD/out-r2" /usr/bin/qemu-arm-static
```

核对动态依赖、未配对拒绝连接、离线样本计数和界面渲染结果。测试在隔离的 ARM 用户态运行，实际无线收发、硬件解码、屏幕和扬声器需要[单独上板验收](validation.md)。

### 配对与安装脚本测试

进入差异 SDK 的 `apps/tools` 目录，或进入解压后应用包的 `tools` 目录。安装脚本测试另需静态链接的 BusyBox 和 `unshare`。检查结果中没有跳过的测试。

```sh
python3 -B test_rawpair.py
(umask 022 && unshare -Ur python3 -B test_install_pair.py -v)
```

这里仅为测试子进程设置 `umask 022`，让模拟的 `/etc` 以 0755 创建。若沿用 002，模拟目录会变成 0775，允许同组用户写入，安装器会按设计拒绝。实际登记仍按[配对步骤](use.md)使用 `umask 077`，无需修改设备的 `/etc` 权限。

## 4. 修改内容与复测

- **接收程序**。先用随附应用核对状态栏、音视频和配对，再在开发副本中修改。保持 A133 与 T113i 媒体协议一致，重新运行[本地自检](quickstart.md)和[双板测试](use.md)。
- **屏幕、驱动或设备树**。常规封装复用固定内核、DTB 和匹配模块，单改 `overlay/` 不会更新这些组件。按 `GETTING_STARTED.md` 使用 `scripts/apply_overlay.sh`，目标选择全新的 SDK 副本。重建匹配的 BSP，更新固定输入、摘要和 `scripts/pack.py` 的校验条件，再上板核对。
- **版本记录**。先在开发副本中移出只对应原成品的 `SDK-PAIRING.json`，修改后运行 `python3 -B scripts/manifest.py`，核对清单并提交自己的源码版本，在全新输出目录重新构建。不要将 `inputs/` 或配对资料放入 Git。
