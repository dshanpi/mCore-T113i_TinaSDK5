# mCore-T113i 使用文档

<div class="intro-copy">
找到你的硬件，再打开对应系统的教程。
这里将硬件资料、应用场景和系统手册分开整理，接线和烧录时始终以自己的硬件组合为准。
</div>

<div class="catalog-grid">
<section class="catalog-card">

## 硬件资料

查手上的板子和模块：规格、接口、引脚、接线，以及能配哪套系统。

**核心板 · 底板 · 显示模块 · 屏幕**

[选择我的硬件](hardware/index.md)

</section>
<section class="catalog-card">

## 应用场景

先选你要做的产品，再看需要的硬件和对应教程。

**CarPlay · 无线接收屏 · 工业 HMI · 墨水屏看板**

[选择应用场景](scenarios/index.md)

</section>
<section class="catalog-card">

## 系统手册

已确定系统？直接阅读它自己的接线、烧录、使用、开发和下载说明。

**HDMI CarPlay · D320 CarPlay · KVM Display · M238 LVDS · EinkOS**

[进入系统手册](systems/index.md)

</section>
</div>

## 直接进入对应系统

<div class="system-list">
<section class="system-entry">

### HDMI CarPlay

<span class="doc-status available">R6 预发布 · 有成套下载</span>

**mCore-T113i ＋ TEST PLUS V1.1 ＋ LT9611 HDMI**

面向 HDMI 车机演示。教程包含硬件接线、首次烧录、手机连接和 SDK 开发。设备身份需本地独立配置。

[开始阅读 HDMI CarPlay 手册](systems/hdmi-carplay/index.md)　[下载镜像与 SDK](systems/hdmi-carplay/downloads.md)

</section>
<section class="system-entry">

### D320 触摸屏 CarPlay

<span class="doc-status">R4 本地调试版 · 暂无公开镜像</span>

**mCore-T113iW ＋ TEST PLUS V1.1 ＋ 3.2 英寸 D320 模组**

直接用 J9 驱动 1024 × 768 触摸屏。已有预装板的用户可以先检查屏幕和触摸，不用重刷或连接手机。

[开始阅读 D320 手册](systems/d320-carplay/index.md)　[已装机自检](systems/d320-carplay/quickstart.md)　[查看屏参和源码](systems/d320-carplay/development.md)

</section>
<section class="system-entry">

### KVM Display 无线接收屏

<span class="doc-status available">R2 预发布 · 新镜像待上板</span>

**A133 DsKVM ＋ 两块 AIC8800D80 ＋ TEST PLUS V1.1 和 D320**

把电脑的 HDMI 画面和声音送到 T113i。顶部显示接收速率与两端信号强度。接收板用独立系统，整机烧录会覆盖原系统。

[上手教程](systems/kvm-display/first-run.md)　[阅读 KVM Display 手册](systems/kvm-display/index.md)　[下载镜像、应用与 SDK](systems/kvm-display/downloads.md)

</section>
<section class="system-entry">

### M238 LVDS 显示

<span class="doc-status historical">历史显示适配</span>

**mCore-T113i ＋ 专用 LVDS 底板 ＋ M238HVN03**

面向 LVDS 屏幕与后续 HMI 开发。教程独立说明线序、屏参、驱动和历史版本，不使用 HDMI 镜像。

[开始阅读 M238 LVDS 手册](systems/lvds/index.md)

</section>
<section class="system-entry">

### EinkOS 墨水屏

<span class="doc-status external">官方教程入口</span>

**硬件与屏幕按 EinkOS 支持列表选择**

进入 EinkOS 的安装与应用教程。当前 TEST PLUS 的墨水屏移植尚未交付。

[查看 EinkOS 系统入口](systems/einkos/index.md)

</section>
</div>

## 开发与维护

使用 AI 修改系统前，先准备对应版本的镜像、差异 SDK 和基础包，见 [AI 与 LYNX 辅助开发](AI-WORKFLOW.md)。

本站维护者请阅读 [分类与发布约定](PLATFORM.md) 和 [文档维护说明](SITE.md)。
