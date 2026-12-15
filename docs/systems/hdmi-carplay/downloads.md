# HDMI R6 下载

**[进入 HDMI R6-DEMO Release](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/hdmi-r6-demo-20261214)**。镜像与对应差异化 SDK 位于同一个 Release，当前按预发布演示版提供。

适用硬件：mCore-T113i、TEST PLUS V1.1、512 MiB DRAM、W25N02KV 256 MiB SPI NAND 和 LT9611 HDMI 模块。音频使用底板 J4/J5，不提供 HDMI 音频。

## 选择需要的文件

| 文件 | 用途 |
|---|---|
| `T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img` | 直接烧录的整机镜像 |
| `T113i_HDMI_R6_DEMO_sdk-diff.tar.gz` | 该镜像对应的差异源码、配套说明与基线检查工具 |
| `README.md` | 本版使用、开发和限制说明 |
| `release.json` | 镜像、SDK、固定源码及基础组件的对应关系 |
| `SHA256SUMS` | 附件校验值 |
| `verify_release.py` | 下载文件完整性检查工具 |
| `image-verification.json` | 镜像和组件检查记录 |
| `hardware-verification.json` | 本镜像的实板验证范围 |
| `public-package-audit.json` | 公开包审查范围与结果 |
| `r6-boot-ui.png` | R6 实板 framebuffer 连接页截图 |

仅烧录时下载 `.img` 和校验文件；继续开发时再下载差异包，并从 [Tina5 SDK 资料页](https://forums.100ask.net/t/topic/7393) 取得基础 SDK。GitHub 自动附带的 Source code 压缩包不代替表中的差异化 SDK。

## 核对版本和完整性

| 项目 | 固定值 |
|---|---|
| Release 标签 | `hdmi-r6-demo-20261214` |
| 镜像构建源码 | `9cb64b6c3a19fd1b0ec16626176d36d385e70db5` |
| 镜像长度 | `146904064` 字节 |
| SDK 差异包长度 | `28668467` 字节 |

镜像 SHA-256：

```text
2f3d07d7ccc882d3dc64ff09e4f46655ef004eb4cd199e99ddc1182643d1d169
```

SDK 差异包 SHA-256：

```text
47d22bddd3a599917b9f2b1a614af02189ba469feeb717cab95a0d34da81bfe4
```

Windows PowerShell 单文件核对：

```powershell
Get-FileHash -Algorithm SHA256 .\T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img
Get-FileHash -Algorithm SHA256 .\T113i_HDMI_R6_DEMO_sdk-diff.tar.gz
```

完整下载表中 10 个附件后，可在下载目录执行：

```sh
python verify_release.py
```

## 下载前了解本版边界

- 已验证整机写入、首次启动、软件重启、Qt 自启、5 GHz 热点、连接页 framebuffer 和协议自检。
- 本版真实手机画面与音频、独立断电冷启动、长期连续播放仍待现场验收。旧增量系统结果单独记录。
- 公开镜像不带设备证书、私钥和手机配对数据，真实 CarPlay 认证需要在本地独立配置自己的设备身份。
- 维护 ADB 有已知断连问题；串口维护可用。实体鼠标尚未映射到手机 CarPlay 画布。
- 基础 SDK 的论坛获取入口尚未与固定组件清单逐项比对；全新 SDK 从零重建尚未验证。

下一步：[烧录](install.md) · [使用](use.md) · [开发](development.md) · [完整验证记录](../../demo-r6.md)。
