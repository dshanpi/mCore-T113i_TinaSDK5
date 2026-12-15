# HDMI / 无线 CarPlay 演示系统

这套系统让 mCore-T113i 通过 LT9611 输出 HDMI 画面，开机进入 Qt 的 CarPlay 连接页面，并准备 5 GHz 热点和蓝牙发现。当前版本是 **R6-DEMO 预发布演示版**，镜像与对应差异化 SDK 已放在 [同一个 Release](downloads.md)。

## 适用硬件

| 部件 | 本版配置 |
|---|---|
| 核心板 | [mCore-T113i](../../hardware/mcore-t113i.md)，512 MiB DRAM |
| 底板 | [TEST PLUS V1.1](../../hardware/test-plus-v11.md) |
| 系统存储 | W25N02KV，256 MiB SPI NAND |
| 显示模块 | [HDMI_LT9611_V10](../../hardware/lt9611.md)，Port A 输入 |
| 显示输出 | 4-lane MIPI DSI → LT9611 → HDMI，固定 1920×1080、约 60 Hz |
| 音频输出 | 底板 J4/J5 的模拟功放；本版不提供 HDMI 音频 |

镜像针对这一组合，不适用于旧 LVDS 底板、128 MiB NAND 或其他未适配的 T113 板型。

## 按你的目标开始

| 你现在的情况 | 从哪里开始 | 这一条能做到什么 |
|---|---|---|
| 第一次拿到板，准备烧录公开镜像 | [接口与接线](wiring.md) → [下载](downloads.md) → [烧录](install.md) → [启动检查](quickstart.md) | 检查连接页、显示、热点、蓝牙发现和本地音频；不需要身份材料 |
| 已经烧好 R6，只想开机测试 | [启动与功能检查](quickstart.md) | 跳过下载和重刷，直接检查现有系统 |
| 已有本地设备身份，要连接 iPhone | [CarPlay 连接与操作](use.md) | 了解身份前提、配对与输入；R6 的真实手机媒体会话仍待验收 |
| 想修改设备树、驱动或应用 | [SDK 开发](development.md) | 准备对应源码、检查基线并应用差异；从零完整生成 R6 镜像尚未闭环 |

没有设备身份时，先完成公开镜像的启动检查即可；不能把“发现了车辆”当作完整 CarPlay 已可用。当前教程仍缺实物排线接触面示意和全新 SDK 完整打包复现，详见 [流程核验与待补项](walkthrough-audit.md)。

## 教程顺序

1. [接线与上电准备](wiring.md)：接好 DSI 模块、HDMI、串口和所需喇叭。
2. [下载镜像与 SDK](downloads.md)：选择 R6 附件并校验完整性。
3. [烧录与首次启动](install.md)：通过 USB FEL 写入 SPI NAND。
4. [启动与功能检查](quickstart.md)：核对版本，检查显示、无线和本地音频。
5. [连接手机与日常操作](use.md)：已有本地设备身份后，继续配对与操作。
6. [使用配套 SDK 开发](development.md)：核对基础 SDK、应用差异，了解完整打包尚缺什么。

![R6 实板 framebuffer：开机后的 CarPlay 连接页](../../public/images/r6-boot-framebuffer.png)

上图来自 R6 实板的 1920×1080 framebuffer，展示开机连接页；它不是手机投屏画面。

## 当前可以确认什么

R6 已完成整机写入、首次启动、软件重启、Qt 自启、5 GHz 热点、连接页 framebuffer 和协议自检。**本版真实手机画面与音频、独立断电冷启动及长期连续播放仍待现场验收。** 历史增量系统的手机画面和音乐实测单独保留，不作为 R6 的验收结论。逐项证据见 [R6 版本与验证记录](../../demo-r6.md)。

公开镜像不包含设备证书、私钥和手机配对数据。新板可启动连接界面、热点和蓝牙发现；完成真实 CarPlay 认证还需要自己的设备身份在本地独立配置。身份配置方法取决于实际持有的材料和本地维护工具，公开包不提供通用认证身份。

维护优先使用串口。R6 默认关闭 ADB，手动开启后有 USB suspend 断连问题。USB 键鼠可操作本地 Qt 页面，实体鼠标尚未映射到手机 CarPlay 画布；麦克风和 Siri 也未验收。

了解应用目标可继续阅读 [CarPlay 车机场景](../../scenarios/carplay.md)。
