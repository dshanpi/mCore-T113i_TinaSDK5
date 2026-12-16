# D320 测试镜像构建

适用目标为 **mCore-T113iW + TEST PLUS V1.1 + D320FPC2403 转接模块**，512 MiB DRAM、W25N02KV 256 MiB SPI NAND。接线和屏参见[本配置说明](README.md)。在 Ubuntu 20.04 x86_64 主机或虚拟机执行下面命令，不是在开发板串口执行。

这里构建原生 DSI 显示与触摸诊断镜像。脚本不访问硬件、不烧录，也不会修改原 SDK。它从已验证的 R6 镜像保留启动与存储组件，重新编译 Linux、DTB 和诊断程序，生成新的根文件系统。

**入口限制：Git 仓库本身还不足以完整构建。** 除 Tina SDK，还必须取得下面两份校验值完全一致的基线文件；它们没有包含在本 Git 仓库中，脚本也不会自动下载。缺少文件时先从该版本的配套交付材料或维护者取得，不能随意换用另一版镜像，也不能从已写入身份材料的运行板直接导出 rootfs 代替。

## 输入与依赖

| 输入 | 来源与要求 |
|---|---|
| Tina5 基础 SDK | [论坛下载入口](https://forums.100ask.net/t/topic/7393)。本次工作目录为 `T113-tina5v1.2-sdk`；组件提交见仓库 `meta/source-manifest.xml` |
| Linux 基线 | `kernel/linux-5.4` Git 对象必须含提交 `b48025609328be3d67e112bdb630ef7128ddfec0`，脚本从此提交 `git archive`，不使用 SDK 工作区里未提交的修改 |
| R6 基线镜像 | `T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img`，146,904,064 bytes，SHA-256 `2f3d07d7ccc882d3dc64ff09e4f46655ef004eb4cd199e99ddc1182643d1d169` |
| 干净 rootfs 种子 | `r6b-demo-rootfs-audit.tar`，111,749,120 bytes，SHA-256 `82dd30fc998c416febc99079bcb48683e3d42d9e58b376571ebea53812046db6` |
| 差异源码 | 本分支的 `overlay/`、`profiles/d320-test/` 和 `meta/source-manifest.xml`，必须完整保留目录关系 |

这套入口使用 SDK 已准备好的交叉工具链和官方打包程序。以下路径缺失时，应先按照该基础 SDK 的说明准备对应 T113i 构建环境；本脚本不会替用户从头编译 Buildroot 工具链。

```text
out/toolchain/gcc-linaro-5.3.1-2016.05-x86_64_arm-linux-gnueabi/bin/arm-linux-gnueabi-gcc
out/t113_i/dshanpi_mcorew/buildroot/buildroot/host/bin/arm-linux-gnueabi-gcc
build/bin/mkfs.ubifs
tools/pack/pctools/linux/android/mkbootimg
tools/pack/pctools/linux/eDragonEx/dragon
tools/pack/pctools/linux/openssl/dragonsecboot
```

主机需 Bash、Python 3.8 或更新版本、Git、GNU Make、GCC、binutils、bc、bison、flex、OpenSSL 开发库、tar/bzip2、coreutils 和 sudo。一般开发依赖可安装为：

```bash
sudo apt-get update
sudo apt-get install build-essential git python3 bc bison flex libssl-dev \
  libncurses-dev libelf-dev zlib1g-dev tar bzip2 sudo
```

还需 SDK 预编译工具可在当前 x86_64 Linux 上运行。若工具存在却提示 `No such file or directory` 或缺少共享库，用 `file 工具路径`、`ldd 工具路径` 检查 ELF 解释器及依赖，不要把该错误当作源码问题。静态工具的 `ldd` 返回 `not a dynamic executable` 属于正常情况。

使用支持 Unix 权限的 Linux 文件系统。新构建目录必须在 SDK 和本源码仓库之外，且尚不存在；不要将输出放进原 SDK 的 `out/`。预留内核源树、对象文件及镜像所需磁盘空间。内存不足时用 `JOBS=2` 或 `JOBS=1` 降低并行度。

## 一键构建

以下假定差异源码已放在 `/home/ubuntu/mCore-T113i_TinaSDK5`，两个种子文件放在 `/home/ubuntu/T113-inputs`。按实际保存位置修改路径。**四个参数依次为 SDK、新构建目录、R6 镜像、干净 rootfs tar。**

```bash
cd /home/ubuntu/mCore-T113i_TinaSDK5
bash profiles/d320-test/build-image.sh \
  /home/ubuntu/T113-SDK/T113-tina5v1.2-sdk \
  /home/ubuntu/T113-SDK/d320-build-new \
  /home/ubuntu/T113-inputs/T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img \
  /home/ubuntu/T113-inputs/r6b-demo-rootfs-audit.tar
```

以普通用户启动即可。脚本只在恢复 rootfs 文件属主和制作 UBIFS 时通过 `sudo` 提权，届时按终端提示输入本机 sudo 密码；不要整套构建都使用 root。再次构建需换一个新目录，失败后保留旧目录与日志定位问题，不会自动覆盖旧产物。

脚本依次执行：

1. 校验输入哈希、固定内核提交、工具位置和输出目录。
2. 复制 `overlay/`、测试 profile、基础清单及两份输入作为构建快照，并记录 Git 提交、未提交状态与逐文件哈希。
3. 从固定内核提交展开源码，覆盖本分支的内核 overlay，使用本分支 `config-5.4` 执行 `olddefconfig` 和 `zImage modules`。
4. 预处理本分支的 `board.dts`，由本次内核生成的 `dtc` 编译 `sunxi.dtb`。
5. 调用 `build-rootfs.sh` 编译诊断程序、安装自启脚本、停用旧 HDMI/CarPlay 相关自启项，制作 UBIFS。
6. 调用 `pack-image.py`，把同一 `sunxi.dtb` 放入 Linux boot image 和 boot package，并由官方工具生成 IMAGEWTY 镜像、校验组件及分区校验和。

没有额外应用仓库历史 `patches/series` 的步骤。本次内核由固定原始提交加当前 `overlay/kernel/linux-5.4` 组成；叠加旧 LVDS/HDMI 补丁会改变构建输入。

完成后出现 `Build completed:` 和镜像完整路径。主要产物如下：

```text
d320-build-new/
  artifacts/
    source-snapshot.json       # 实际使用的源码文件 SHA-256
    source-status.txt          # 源码 Git 状态；无 Git 时明确记录
    BUILD-SHA256SUMS           # 输入、源码快照及主要构建输出校验值
    config.log kernel.log dtc.log rootfs.log pack.log
    zImage sunxi.dtb kernel.config d320-fb-test
  rootfs-build/rootfs.ubifs
  kernel-out/vmlinux
  pack-d320-r1/
    T113i_TEST_PLUS_D320_MIPI_R1.img
    SHA256SUMS
    pack-verification.json
```

在主机上校验最终镜像：

```bash
cd /home/ubuntu/T113-SDK/d320-build-new/pack-d320-r1
sha256sum -c SHA256SUMS
```

预期显示 `.img: OK`。`pack-verification.json` 中 `checksums_passed` 和 `protected_boot_storage_components_unchanged` 应为 `true`。任一步失败都会中止；内核失败查看 `artifacts/kernel.log`，DTS 失败查看 `artifacts/dtc.log`，rootfs 失败查看 `artifacts/rootfs.log`，打包失败同时查看 `artifacts/pack.log` 与 `pack-d320-r1/` 中的工具日志。

## 只重新打包已有编译产物

已经完成内核、DTB、rootfs 编译时，不必为单纯打包再编内核。下面命令适用于已存在的 `/home/ubuntu/T113-SDK/d320-build-20261216-r1` 构建目录，`repack-d320-new` 必须尚不存在。

```bash
cd /home/ubuntu/mCore-T113i_TinaSDK5
work=/home/ubuntu/T113-SDK/d320-build-20261216-r1
python3 profiles/d320-test/pack-image.py \
  --base-image "$work/inputs/base-r6.img" \
  --sdk /home/ubuntu/T113-SDK/T113-tina5v1.2-sdk \
  --output-dir "$work/repack-d320-new" \
  --image-name T113i_TEST_PLUS_D320_MIPI_R1.img \
  --kernel "$work/artifacts/zImage" \
  --kernel-dtb "$work/artifacts/sunxi.dtb" \
  --uboot-dtb "$work/artifacts/sunxi.dtb" \
  --rootfs "$work/rootfs-build/rootfs.ubifs" \
  --vmlinux "$work/kernel-out/vmlinux"
```

此工具逐字节保护 R6 的 boot0、U-Boot 本体、UART0 环境和 NAND 分区信息。R6 的 U-Boot 已禁用 DISP；这里保留该本体，**没有重新编译 U-Boot**。允许变化的是 DTB、boot package、kernel boot、rootfs、相应校验项及新内核的调试 ELF 包。不要使用原 SDK 旧 `out/pack_out` 代替 R6，那里可能还保留旧 LVDS/UART3 产物。

UBIFS 参数固定为 `-m 4096 -e 258048 -c 375 -F -x zlib`，用于本候选的 W25N02KV 存储布局。改变 NAND 型号、页面几何或分区时不能继续照搬该布局。固件不会因名称相似就适用于其他核心板。

## 验证范围与交付边界

2026-12-16 已实际执行的分步流程包括：独立内核编译、DTB 编译、诊断程序/rootfs 构建，以及官方工具整机打包。首份 D320 候选为 147,141,632 bytes，SHA-256 为 `710a4239c57b1d29f38b5e906cc9328105522c35f67168fab25299398f58701a`。**新增的 `build-image.sh` 只是把这些阶段串接成入口，尚未端到端重跑；语法检查通过不能替代完整构建复现。** 后续源码或工具状态可能改变输出，不承诺与这份候选逐字节相同。

打包工具另有两项已执行检查：未经修改的 R6 提取后重包，与原镜像逐字节一致；原组件经过 `mkbootimg` 和 `dragonsecboot` 重建后，`boot.fex` 与 `boot_package.fex` 仍与原件一致。这些验证证明对应容器路径工作正常，不能证明新屏已点亮。

本入口编译 `modules`，但当前 `build-rootfs.sh` **未将新模块安装进 rootfs**，沿用种子内模块并停用本诊断不需要的无线、媒体初始化。显示与触摸所需配置按本分支内核处理。若以后恢复其他外设的模块功能，需要单独处理 `modules_install`、版本匹配、依赖与实测，不能把本 profile 当作全外设镜像。

干净种子已按上述哈希固定。rootfs 脚本会拒绝已知的 MFi、配对、蓝牙配对库、SSH 和 shell 历史路径，但这是有限检查；`pack-image.py` 只检查镜像容器与组件关系，不负责完整隐私审查。公开发布前仍需检查 rootfs 内容、私有资产和对应源码，依照仓库发布门禁将镜像与差异 SDK 配套交付。

构建脚本不更新实板验收状态。烧录、启动、屏上图案、真实手指触摸和中断结果应在该镜像的单独验证记录中逐项记载；旧 HDMI/CarPlay 镜像的实测不能代替新 DSI 镜像验收。具体接线和最新功能状态以[配置说明](README.md)及该版本发布记录为准。
