# KVM Display R2 镜像、应用与 SDK

[打开 R2 预发布及全部附件](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/tag/kvm-display-r2-20261221)

第一次使用请跟着[上手教程](first-run.md)操作。只想看画面、听声音时，下载镜像、双端应用和校验文件即可。

本版面向 **mCore-T113iW、512 MiB、W25N02KV 256 MiB SPI NAND、TEST PLUS V1.1、D320 屏和 AIC8800D80 SDIO**。新镜像待上板验证。弱信号下曾出现突发掉帧和声卡欠载，默认接收方案额外缓冲 220 ms。使用前查阅[完整验证范围](validation.md)。

## 按用途选择文件

| 文件 | 用途 |
|---|---|
| [T113i_D320_KVM_Display_R2.img](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/T113i_D320_KVM_Display_R2.img) | 写入 T113i 的 SPI NAND，整机替换原系统 |
| [DsKVM_Direct80_R2_Apps.tar.gz](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/DsKVM_Direct80_R2_Apps.tar.gz) | 双板应用与配对工具。A133 使用 tx，T113i 使用 rx。R2 镜像内已带接收应用 |
| [T113i_D320_KVM_Display_R2_SDK.tar.gz](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/T113i_D320_KVM_Display_R2_SDK.tar.gz) | 含对应版本的差异源码、overlay、构建步骤和基础组件清单 |
| [SHA256SUMS](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/SHA256SUMS) · [release.json](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/release.json) | 核对每个附件、镜像和 SDK 对应的源码提交 |
| [image-verification.json](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/image-verification.json) · [hardware-verification.json](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/hardware-verification.json) | 分别记录镜像封装检查和实板验证状态 |
| [arm-smoke.txt](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/arm-smoke.txt) | 隔离环境中的 ARM 程序测试记录 |
| [README.md](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/README.md) · [APPLICATIONS.md](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/APPLICATIONS.md) · [GETTING_STARTED.md](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/GETTING_STARTED.md) | 版本说明、双板应用操作和开发指南 |
| [osd-preview.png](https://github.com/dshanpi/mCore-T113i_TinaSDK5/releases/download/kvm-display-r2-20261221/osd-preview.png) | 顶部状态栏预览，使用示例数值 |

A133 需要已有支持本机回放状态、媒体状态、授权和拉流接口的 DsKVM 系统、`wpa_cli` 和 `/usr/lib/dskvm-presence/presence-wpa`。请先按[双板运行要求](use.md)核对发送端。单独下载接收镜像只能先做本地测试。GitHub 自动生成的 Source code 归档缺少差异 SDK 中的构建输入。

## 核对镜像和源码

以下数值对应 R2 预发布的原始镜像 `T113i_D320_KVM_Display_R2.img`。请从 `dshanpi/mCore-T113i_TinaSDK5` 的固定标签 `kvm-display-r2-20261221` 下载，核对来源后再检查文件完整性。

| 核对项 | 预期值 |
|---|---|
| 构建提交 | [8d501c77ab2149317395e106164f34a0fc9a6c86](https://github.com/dshanpi/mCore-T113i_TinaSDK5/commit/8d501c77ab2149317395e106164f34a0fc9a6c86) |
| 镜像大小 | 122,635,264 字节 |
| 镜像 SHA-256 | `df3ad0ad484595dd90a2214d6e94e7e4d60568f749ada7be75fe610924e9d014` |

`release.json` 的 `source_commit`、`image.bytes`、`image.sha256` 应与上表一致。开发者还需核对差异 SDK 内的 [SDK-PAIRING.json](development.md)。分支可能有后续提交，复核本版时使用表中的构建提交。

## 在下载电脑校验

将选好的附件、SHA256SUMS 和 release.json 保存在同一新目录。Linux 下下载全部附件时运行 `sha256sum -c SHA256SUMS`。若只下载部分文件，执行以下命令，并逐项确认所需文件在结果中均显示 `OK`。

```sh
sha256sum -c --ignore-missing SHA256SUMS
```

Windows PowerShell 可以单独检查镜像。将文件大小和 64 位十六进制摘要与上表比对，摘要字母不区分大小写。

```powershell
(Get-Item -LiteralPath .\T113i_D320_KVM_Display_R2.img).Length
Get-FileHash .\T113i_D320_KVM_Display_R2.img -Algorithm SHA256
```

校验失败、文件缺少或版本不符时，先从本页指定标签重新下载。校验通过后再[烧录](install.md)、[配对](use.md)或[开发](development.md)。
