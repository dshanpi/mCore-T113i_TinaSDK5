# 系统镜像与差异化 SDK 下载

**同一系统版本的镜像与差异化 SDK 放在同一个 GitHub Release。** 下载前先核对板型、存储容量和显示接口；修改开发时使用该 Release 指定的源码与基础 SDK，不把分支最新代码当作旧镜像对应源码。

## HDMI 开机演示 R6

[进入 R6-DEMO Release 下载页](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/hdmi-r6-demo-20261214)

| 项目 | 内容 |
|---|---|
| 发布标签 | `hdmi-r6-demo-20261214` |
| 发布类型 | 预发布演示版 |
| 核心板与底板 | mCore-T113i / TEST PLUS V1.1 |
| 内存与存储 | 512 MiB DRAM / W25N02KV 256 MiB SPI NAND |
| 显示与音频 | LT9611 HDMI 1080p / 底板 J4、J5 模拟功放 |
| 镜像 | `T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img` |
| 配套差异化 SDK | `T113i_HDMI_R6_DEMO_sdk-diff.tar.gz` |
| 镜像对应源码 | `9cb64b6c3a19fd1b0ec16626176d36d385e70db5` |

Release 同时提供版本说明和校验文件。系统镜像用于直接烧录；SDK 差异包用于覆盖到指定基础 SDK 后修改、构建。GitHub 自动生成的“Source code”压缩包不替代明确列出的镜像配套 SDK。

### 同一个 Release 的附件

| 文件 | 用途 |
|---|---|
| `T113i_TEST_PLUS_HDMI_CarPlay_R6_DEMO.img` | 直接烧录的系统镜像 |
| `T113i_HDMI_R6_DEMO_sdk-diff.tar.gz` | 该镜像的差异源码、SDK 配套说明与基线检查工具 |
| `README.md` | 使用、开发和限制说明 |
| `release.json` | 镜像、SDK、固定源码与基础组件的对应关系 |
| `SHA256SUMS` | 附件校验值 |
| `verify_release.py` | 下载文件完整性检查工具 |
| `image-verification.json` | 镜像与组件检查记录 |
| `hardware-verification.json` | 当前镜像的实板验证范围 |
| `public-package-audit.json` | 公开包审查范围与结果 |
| `r6-boot-ui.png` | R6 实板 framebuffer 连接页截图 |

完整下载这 10 个附件后，可在该目录执行 `python verify_release.py` 检查完整性。只下载镜像时，按下方 SHA-256 单独核对即可。

镜像 SHA-256：

```text
2f3d07d7ccc882d3dc64ff09e4f46655ef004eb4cd199e99ddc1182643d1d169
```

镜像长度为 `146904064` 字节。下载完成后核对 Release 的校验文件，再按 [安装与使用](INSTALL.md) 烧录。

### 本版已验证与未验证

- 已验证：整机写入、首次启动、软件重启、Qt 自启、5 GHz 热点、连接页 framebuffer、协议自检。
- 未完成：本版真实手机画面与音频现场复测、独立断电冷启动及长期连续播放验收。
- 已知问题：手动开启维护 ADB 后可能因 USB suspend 断连，维护应优先使用串口。
- 使用条件：公开镜像不含设备身份；全新板不配置自己的身份材料就不能完成真实 CarPlay 认证。
- 开发条件：基础 SDK 从 [Tina5 SDK 资料页](https://forums.100ask.net/t/topic/7393) 获取，准确基线以组件提交清单为准；不要叠加该帖另一款 T113s3-Pro 扩展补丁。未验证全新 SDK 从零重建。

完整记录见 [R6 验证说明](demo-r6.md)。旧 R2 增量系统的手机和音频实测不能替代 R6 的现场验收。

## 历史与其他系统

| 系统 | 获取入口 | 注意 |
|---|---|---|
| M238HVN03 双路 LVDS | [历史开发分支](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/feature/m238-drive-r9-lvds) | 历史资料入口，不表示已有同规格的新 Release 附件；硬件与 HDMI 目标不同 |
| EinkOS | [官方文档与下载指引](https://dshanpi.github.io/EinkOS/) | 按 EinkOS 自己的板型与版本说明下载 |

没有对应 Release 的组合，不提供假定可用的镜像下载按钮。每次新发布都应同时补齐镜像、差异化 SDK、适用硬件和开发说明。
