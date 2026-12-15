# mCore-T113i 系统与开发资料

使用介绍、硬件规格、接口与开发说明统一放在 GitHub Pages；每个系统版本的镜像和配套差异化 SDK 放在同一个 GitHub Release。

- [文档与使用入口](https://dshanpi.github.io/mCore-T113i_TinaSDK5/)
- [系统下载与适用硬件](https://dshanpi.github.io/mCore-T113i_TinaSDK5/downloads/)
- [HDMI R6 演示版镜像与配套差异 SDK](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/hdmi-r6-demo-20261214)
- [HDMI 适配开发分支](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/1080p-hdmi-display)
- [文档与发布 Skill 门禁](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/docs/platform-catalog/skills/dshan-system-release/SKILL.md)

## 基础 SDK

[Tina5 SDK 基础包：百问网论坛下载](https://forums.100ask.net/t/topic/7393)。

下载基础包后，按对应 Release 差异包中的 `GETTING_STARTED.md` 操作，并用 `meta/source-manifest.xml` 核对固定组件版本。不要叠加论坛中另一款 T113s3-Pro 板的扩展补丁；GitHub 自动生成的 Source code 附件也不能代替配套差异 SDK。

## 当前版本

HDMI R6 是 TEST PLUS V1.1＋LT9611、W25N02KV 256 MiB SPI NAND 的**预发布演示版**。镜像不含产品证书、私钥和手机配对数据；新板完成 CarPlay 认证需要在本地单独配置设备身份。

全新 SDK 从零编译、本版真实手机画面与音频复测、独立断电冷启动和长期播放仍未验收。完整适用范围、验证结果与限制以 [Release](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/hdmi-r6-demo-20261214) 为准。

## 历史覆盖式差异备份说明

以下保留原仓库说明及历史路径；开发当前 HDMI 版本请使用对应 Release 内的说明。

包含：`repo status` 中实际新增/修改的源码、配置、下载包、固件包；未追踪目录完整展开复制。

排除：`out/`、`bak/`、`project/`、`a133-tina-aidesktop/`、`tools/OpenixCLI/`、`tools/serial_agent/`、`prebuilt/rootfsbuilt/`、`.local_patch/`、编译缓存目录。

注意：`openwrt/target/` 和 `openwrt/openwrt/target/` 是源码配置目录，不按缓存排除。

使用：
```sh
/path/to/a133-tina-aidesktop/scripts/apply_overlay.sh /path/to/TinaSDK
# 审查 meta/delete_list.txt 后，如需删除：
/path/to/a133-tina-aidesktop/scripts/apply_deletes.sh /path/to/TinaSDK
```
