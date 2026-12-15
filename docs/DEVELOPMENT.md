# 使用差异化 SDK 开发

每个系统版本的 Release 同时提供镜像和对应 SDK 差异包。**基础 SDK＋该版本差异包**组成开发基础；差异包不是完整厂商 SDK，也不能从任意版本的 SDK 直接套用。

## R6 对应关系

| 项目 | 固定值或来源 |
|---|---|
| 发布入口 | [HDMI R6-DEMO Release](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/hdmi-r6-demo-20261214) |
| 差异包 | `T113i_HDMI_R6_DEMO_sdk-diff.tar.gz` |
| 构建源码 | `9cb64b6c3a19fd1b0ec16626176d36d385e70db5` |
| 基础 SDK | [用户指定的 Tina5 SDK 获取页](https://forums.100ask.net/t/topic/7393)，准确基线以包内组件提交清单为准 |
| 目标配置 | `t113_i / dshanpi_mcorew / linux-5.4 / buildroot` |
| Buildroot defconfig | `sun8iw20p1_testplus_hdmi_defconfig` |
| 接收端上游 | AllPlay `9086b0d52c22e3cde3ff8e80872d9fba4590fb71` |

基础 SDK 从 [Tina5 T113 SDK 资料页](https://forums.100ask.net/t/topic/7393) 的基础源码入口取得。该页面也列出 **T113s3-Pro 扩展补丁**，它不是本项目的 mCore-T113i TEST PLUS 目标；不要把那份其他板型的补丁叠加到当前目标。

下载基础 SDK 后，按本 Release 差异包的 `GETTING_STARTED.md`、`SDK-PAIRING.json` 和 `meta/source-manifest.xml` 核对组件提交，再应用本包。论坛页面地址是获取入口，不代替精确基线核验；也可使用自己已有且核对一致的 SDK 工作副本。

历史 R6 使用已准备的厂商 SDK 工作基础，**尚未完成全新 SDK 从零全量编译和镜像逐字节复现的验证**。差异源码与镜像已固定，不把这项限制写成已通过。

## 差异包包含什么

- `overlay/`：设备树、驱动、应用、配置与根文件系统增量。
- `scripts/`：覆盖、校验和 R6 演示 rootfs 构建工具。
- `meta/`：文件校验、差异范围和基础组件提交。
- `patches/`：历史补丁；`patches/series` 用于旧 LVDS 基线，不能在当前 HDMI overlay 后盲目重复应用。
- 镜像与源码配对说明、基线校验工具及该提交对应的开发资料。

文档站可能比镜像更新。开发固定镜像时，以 Release 指定提交和包内说明为准；需要使用分支后续修复时，应建立自己的新版本并重新测试。

## 覆盖与基础构建

在 Linux 主机上准备匹配的 SDK 工作副本，保留原始基线。解压差异包后，先按包内说明核验基础组件，再进入其源码目录执行；覆盖脚本会修改目标 SDK 中的对应路径，并校验文件与符号链接。

```sh
./scripts/apply_overlay.sh /path/to/T113-tina5v1.2-sdk
cd /path/to/T113-tina5v1.2-sdk
./build.sh autoconfig -o buildroot -i t113_i -b dshanpi_mcorew -n default -k linux-5.4
./build.sh bootloader
./build.sh
./build.sh pack
```

上面的 SDK 目录名仅为示例，准确版本由组件提交核对。以上是基础系统构建；完整无线演示还需要固定版本接收端、运行库和 R6 rootfs 组装步骤，不能只运行基础 `build.sh` 就视为已生成发布中的 R6 镜像。

## 完整演示所需步骤

1. 按 [无线开发记录](wireless.md#构建) 构建固定版本接收端，准备 FAAD2、Opus 与厂商媒体库。
2. 保存 `wireless/build.sh` 输出的程序及 `runtime-lib/`，不要只复制主程序。
3. 将构建输出通过 `T113_WIRELESS_BUILD` 提供给 rootfs 集成，按 [R6 构建记录](demo-r6.md#构建) 运行 `build_test_rootfs.sh`。
4. 使用匹配的已验证打包组件完成整机镜像；核验 boot0、U-Boot、内核、设备树和分区表，不能混用其他板的组件。
5. 生成新版本、校验文件和变更说明，在自己的目标板上重新验证。

该历史流程依赖已准备好的 rootfs 和打包组件；Release 说明记录可取得的材料及仍存在的复现限制，不能把差异包称为开箱即编译的完整 SDK。

## 修改入口

| 想修改什么 | 入口 |
|---|---|
| 引脚、显示时序与板级配置 | [board.dts](../overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts) |
| LT9611 面板启动 | [testplus_lt9611.c](../overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/lcd/testplus_lt9611.c) |
| HDMI 桥片配置 | [lt9611ctl.c](../overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/lt9611ctl.c) |
| Qt 与无线应用 | [固定提交的应用目录](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/9cb64b6c3a19fd1b0ec16626176d36d385e70db5/overlay/buildroot/buildroot-201902/board/m238hvn03-lvds) |
| 无线与音频实现 | [无线开发记录](wireless.md) |

## AI 辅助开发

可以将 Release 说明、准确源码目录、目标板配置和当前任务交给 AI。通过 LYNX 连接串口、下载口或其他已开放的硬件工具，在本地或远程 SDK 主机上修改与构建，再烧录验证。具体能力以当前 LYNX 与 SDK 工具实际提供的接口为准。

提供本地连接信息时不要提交到公共仓库。证书、私钥和配对数据继续独立保管；公开差异包不依赖实际秘密值才能解包或查看源码。
