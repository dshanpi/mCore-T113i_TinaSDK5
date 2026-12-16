# D320 R4 文件与校验

**R4 为本地调试版，尚未发布公开的 GitHub Release。** 如果已经预装了系统，请先做 [开机检查](quickstart.md)。如果需要刷空白板，请向套件提供方索取 **D320 R4、TEST PLUS V1.1、W25N02KV 256 MiB** 对应文件。没有匹配的 IMG 时停在这里，别用 HDMI R6、旧 LVDS 或其他容量的镜像代替。

## 先选要用的文件

| 任务 | 文件或链接 |
|---|---|
| 写入 SPI NAND | `T113i_TEST_PLUS_D320_CarPlay_R4.img`，142,504,960 字节 |
| 在 Tina5 上继续开发 | `T113i_D320_CarPlay_R4_Differential_SDK.tar.gz`，28,715,152 字节 |
| 核对完整交付目录 | `SHA256SUMS`、`release.json`、`build-manifest.json`、`hardware-verification.json` |
| 暂时没有本地包，先看实现 | [对应镜像的固定源码](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/a2e811efe6c1f811a265682213094e34eb1e22fd) · [开发入门](development.md) |
| 准备开发环境 | [Tina5 SDK 基础包](https://forums.100ask.net/t/topic/7393) · [固定组件清单](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/a2e811efe6c1f811a265682213094e34eb1e22fd/meta/source-manifest.xml) |
| 安装烧录工具 | [LYNX Imager 各平台安装包](https://github.com/dshanpi/lynx-imager/releases) |

差异包中的 `SDK-PAIRING.json` 用来核对镜像和源码。GitHub 自动生成的 Source code 压缩包没有这份配套记录。开发分支后续会更新，R4 构建来源始终是 `a2e811efe6c1f811a265682213094e34eb1e22fd`。

## 验证手头的文件

在电脑上打开保存文件的目录。只拿到 IMG 时先校验第一项，开发时再校验差异包。下面两种方式任选一种。

**Windows PowerShell**

```powershell
Get-FileHash -Algorithm SHA256 .\T113i_TEST_PLUS_D320_CarPlay_R4.img | Format-List
Get-FileHash -Algorithm SHA256 .\T113i_D320_CarPlay_R4_Differential_SDK.tar.gz | Format-List
```

**Linux 终端**

```bash
sha256sum T113i_TEST_PLUS_D320_CarPlay_R4.img
sha256sum T113i_D320_CarPlay_R4_Differential_SDK.tar.gz
```

IMG 的 SHA-256 应为

```text
ee47f0908fb8d4b462c6fc9876d916f0becaefb702cb430f0cd3d623ae3e4b02
```

差异 SDK 的 SHA-256 应为

```text
b7cd9fef09a7a90facc9b823af5087fdc91a5f5ef99e181669ca7f2cdc45cb63
```

比对全部 64 位十六进制字符，忽略大小写。若有完整目录，也可在 Linux 运行 `sha256sum -c SHA256SUMS`，本次完整交付目录共 30 项。只下载了部分文件时应分别校验，整目录命令会报告其他项目缺失。

**哈希不符就停止。** 检查下载是否完整、是否混入其他批次或自行修改的包。确认无误后进入 [烧录教程](install.md)。需要查供电和针脚时可直接打开 [底板原理图](../../public/hardware/test-plus-v11.pdf) 与 [D320 模组原理图](../../public/hardware/dsi-tft-d320c2403-v11.pdf)。
