# KVM Display R2 构建与验证

## 固定输入

在 Linux x86_64 上准备 [Tina5 T113-i SDK v1.2](https://forums.100ask.net/t/topic/7393)，核对 meta/source-manifest.xml。论坛下载包与构建机工作副本尚未做全量比对。需要已经构建好的 out/t113_i/dshanpi_mcorew/buildroot/buildroot，包含 host、staging、GCC 7.3、sdk_player、sdk_base、Opus、ALSA、FreeType、OpenSSL 1.1 和 libnl。还需可运行的 build/bin/mkfs.ubifs、tools/pack/pctools/linux/eDragonEx/dragon、32 位兼容库、GNU tar、make、GCC/G++、Python 3.9+、Bash、fakeroot、binutils 和 sha256sum。

从同一 Release 下载 T113i_D320_KVM_Display_R2_SDK.tar.gz。Git 分支只保存源码与输入摘要，使用分支时需补上配套 SDK 的 inputs 目录。不要将其他板型补丁叠入本版。

```sh
tar xzf T113i_D320_KVM_Display_R2_SDK.tar.gz
cd T113i_D320_KVM_Display_R2_SDK
export SDK=/path/to/T113-tina5v1.2-sdk
sha256sum --quiet -c inputs.sha256
sha256sum --quiet -c meta/receiver.sha256
(cd overlay && sha256sum --quiet -c ../meta/overlay.sha256)
bash scripts/build.sh "$PWD/out-r2"
```

输出目录须不存在，建议空闲 2 GiB。成功后检查 out-r2/pack/T113i_D320_KVM_Display_R2.img 和 out-r2/image-verification.json。编译日志在 out-r2/bin/compile.log，封装日志在 out-r2/pack/dragon.log。UBIFS 的 UUID 与时间可能使重建摘要不同。SDK-PAIRING.json 只绑定原发布成品，修改开发副本前移出该文件，运行 python3 -B scripts/manifest.py，核对清单，再提交自己的 Git 版本并在新的输出目录编译。不要将 inputs 或配对文件纳入 Git。

## 怎样继续开发

- 应用构建入口是 apps/src/build.sh。播放器由 rx-jitter/player.cpp、generate.py、live.py 及 rawdata/rxplayer 生成。修改生成器时先跑自带的主机测试。direct/direct81.c、repair81.h 和 playout.h 负责有界分片恢复和播放调度，direct/direct.c 提供原前向纠错模式。display 下的 rf80.c、signal.sh 和 osd80.c 提供双端状态，app/panel.cpp 绘制等待页。
- 仅重建接收程序可设 `export B=$SDK/out/t113_i/dshanpi_mcorew/buildroot/buildroot` 后运行 `RX_ONLY=1 sh apps/src/build.sh`。输出目录见末行。应用包的 rx 还需 apps/tools/install-pair.sh。发送端完整重建需 A133-Tina5.0-v0.9，A 变量指向 SDK 目录，包含 gcc-1130、a133/b6 的 staging_dir 及 OpenSSL。安装 Go 1.23.4，运行 `sh apps/src/build.sh`。若 SKIP_GO=1，在 apps/src/dslink 中执行 `go test ./cmd/livefeed ./fixture ./proto` 和 `GOOS=linux GOARCH=arm64 CGO_ENABLED=0 go build -trimpath -ldflags="-s -w" -o livefeed ./cmd/livefeed`，再将 livefeed 复制到输出的 tx 目录。
- inputs/bsp 只保留已验证 D320 硬件基线的非根分区与封装清单。inputs/runtime.tar 为清洁运行时及匹配的驱动模块，inputs/wpa 是对应 Buildroot 的 wpa_supplicant 2.7、wpa_cli、功能开关清单及许可。用户身份在首次登记后单独写入，镜像不带配对。上游库与固件沿用对应许可。
- 板级基础来自本仓库 D320 适配 a2e811efe6c1f811a265682213094e34eb1e22fd。可在单独的全新 SDK 副本执行 `bash scripts/apply_overlay.sh /path/to/sdk-copy`。检查 meta/overlay-symlinks.tsv 和脚本末尾校验。目标为 dshanpi_mcorew，Buildroot 配置为 sun8iw20p1_dskvm_d320_defconfig。post-build.sh 由 scripts/stage.sh 提供 RX_SRC、RX_BIN 和 RX_REV。常规封装复用固定内核、双份 DTB 和匹配模块，单改 overlay 不能改变已固定的组件。变更板级硬件须重新构建匹配 BSP、更新 inputs、摘要和 scripts/pack.py 的断言，再做完整验证。

## 验证边界

可在支持用户命名空间的 Linux 主机安装 bubblewrap 和 qemu-arm-static 后运行 `bash tests/smoke.sh "$PWD/out-r2" /usr/bin/qemu-arm-static`。它在隔离的无设备环境中检查动态链接、拒绝无身份连接、离线帧处理和界面渲染。镜像审计范围见 image-verification.json。独立配对测试在 apps/tools 下执行 `python3 -B test_rawpair.py`。使用静态 BusyBox 的 Linux 可另运行 `unshare -Ur python3 -B test_install_pair.py -v`。整机还需实测写入、启动、无线、屏幕、扬声器及断流恢复。当前没有全新 Tina SDK 从零编译的验收记录。
