# 按应用场景选择教程

先选你想做的产品。每个场景页会列出需要的硬件、对应系统以及从哪里开始；烧录和开发命令放在所选系统自己的手册里。

<div class="scenario-list">
<section class="scenario-entry">

## CarPlay 车载娱乐

把 iPhone 的 CarPlay 画面送到 HDMI 显示器，通过底板功放播放音乐。

- **硬件组合**：mCore-T113i＋TEST PLUS V1.1＋LT9611。
- **对应系统**：HDMI CarPlay R6 预发布演示版。
- **开始之前**：真实手机认证需要在本地配置设备身份，公开镜像不含身份材料。

[查看 CarPlay 场景教程](carplay.md)

</section>
<section class="scenario-entry">

## 工业 HMI

以 LVDS 大屏显示状态、参数和操作界面，作为设备人机界面的显示基础。

- **硬件组合**：mCore-T113i＋专用 LVDS 底板＋M238HVN03。
- **当前基础**：历史 LVDS 显示适配及 Qt 演示。
- **需要继续开发**：触摸输入、现场通信、业务界面与工业可靠性。

[查看工业 HMI 场景教程](hmi.md)

</section>
<section class="scenario-entry">

## 墨水屏信息看板

制作日历、天气和状态信息等墨水屏应用，从 EinkOS 的硬件支持与教程开始。

- **对应系统**：EinkOS。
- **硬件要求**：按 EinkOS 官方文档选择。
- **本仓库状态**：提供独立入口；TEST PLUS 的墨水屏移植尚未交付。

[查看墨水屏场景教程](eink.md)

</section>
</div>

已经确定系统？直接进入 [系统手册](../systems/index.md)。只需要查引脚或接口？进入 [硬件资料](../hardware/index.md)。
