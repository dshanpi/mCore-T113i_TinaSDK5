# 选择系统

每套系统有自己的硬件要求、教程和版本下载。进入一套手册后，左侧目录只显示该系统的接线、使用和开发资料。

<div class="catalog-grid system-catalog">
<section class="catalog-card">

## HDMI CarPlay

<span class="doc-status available">R6 预发布 · 有成套下载</span>

**TEST PLUS V1.1 ＋ LT9611 HDMI**

使用 512 MiB DRAM、W25N02KV 256 MiB SPI NAND。开机连接界面、无线发现与底板扬声器演示；真实手机认证需要本地设备身份。

[进入系统手册](hdmi-carplay/index.md)

[接线](hdmi-carplay/wiring.md) · [烧录](hdmi-carplay/install.md) · [使用](hdmi-carplay/use.md)

[下载镜像与 SDK](hdmi-carplay/downloads.md)

</section>
<section class="catalog-card">

## D320 触摸屏 CarPlay

<span class="doc-status">R4 本地调试版 · 未公开发布</span>

**TEST PLUS V1.1 ＋ D320 3.2 英寸模组**

J9 直连 MIPI DSI，屏幕自带触摸。实测开机界面与本地视频输出，R4 的手机会话仍待复测。

[进入系统手册](d320-carplay/index.md)

[接线](d320-carplay/wiring.md) · [已装机自检](d320-carplay/quickstart.md) · [故障排查](d320-carplay/troubleshooting.md)

[版本与源码](d320-carplay/downloads.md)

</section>
<section class="catalog-card">

## KVM Display 无线接收屏

<span class="doc-status available">R2 预发布 · 新镜像待上板</span>

**TEST PLUS V1.1 ＋ D320 ＋ 双 AIC8800D80**

接收 A133 DsKVM 的 HDMI 画面和 Opus 声音。先做本机自检，再配置双板身份。无线联调仍有突发掉帧和音频欠载。

[上手教程](kvm-display/first-run.md) · [进入系统手册](kvm-display/index.md)

[接线](kvm-display/wiring.md) · [烧录](kvm-display/install.md) · [双板配对](kvm-display/use.md)

[下载镜像、应用与 SDK](kvm-display/downloads.md)

</section>
<section class="catalog-card">

## M238 LVDS 显示

<span class="doc-status historical">历史显示适配</span>

**专用 LVDS 底板 ＋ M238HVN03.3**

历史配置为 512 MiB SPI NAND。独立提供屏线、屏参和 Qt 显示开发资料；尚无按当前交付约定配套的公开 Release。

[进入系统手册](lvds/index.md)

[接线](lvds/wiring.md) · [显示与 SDK 开发](lvds/development.md)

[查看历史版本与源码](lvds/downloads.md)

</section>
<section class="catalog-card">

## EinkOS

<span class="doc-status external">独立项目 · 官方教程</span>

**硬件与屏幕按 EinkOS 支持列表选择**

面向墨水屏应用，进入原项目的硬件支持、安装和开发教程。本仓库当前 TEST PLUS 的移植尚未交付。

[进入系统介绍](einkos/index.md)

[阅读 EinkOS 官方教程](https://dshanpi.github.io/EinkOS/)

</section>
</div>

## 还没确定选哪个系统

- 已有硬件：先到 [硬件资料](../hardware/index.md) 核对底板、存储和显示接口。
- 先有产品想法：到 [应用场景](../scenarios/index.md) 选择 CarPlay、无线接收屏、工业 HMI 或墨水屏看板。

## 镜像与 SDK 成套下载

已发布版本在同一个 GitHub Release 提供系统镜像、对应差异化 SDK、固定源码提交和校验文件。镜像用于烧录；指定基础 SDK 加同版本差异包用于开发。

相同核心板不代表镜像通用。GitHub 自动生成的 Source code 归档也不能代替对应版本的 SDK 差异包。
