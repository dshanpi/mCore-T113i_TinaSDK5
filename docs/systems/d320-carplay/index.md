# D320 触摸屏 CarPlay 系统

<span class="doc-status">R4 本地调试版 · 暂无公开镜像及配套 SDK 下载</span>

**屏幕只有 3.2 英寸，排线从底板 J9 直接接到屏幕模组 P1？** 这就是本手册适用的组合。预装 R4 的板子接好屏幕和电源就能看界面，手机可以稍后再接。

| 手上有什么 | 下一步 | 能看到什么 |
|---|---|---|
| 已装好系统的板子 | [上电自检](quickstart.md) | 版本号、1024 × 768 界面、触摸和无线状态 |
| 核心板、底板和屏幕 | [找到接口](wiring.md) → [确认能否取得 R4](downloads.md) | 明确排线方向和目标 NAND，拿到匹配 IMG 后再[烧录](install.md) |
| 已完成身份配置的演示板 | [连接 iPhone](use.md) | 依次检查发现、配对、无线连接和视频 |
| 想做自己的界面 | [取得固定源码](development.md) → [编译打包](build.md) | 从修改一个标题开始，了解哪些工具和基线文件还需准备 |
| 背光亮但看不见图案 | [按现象排查](troubleshooting.md) | 区分接线、版本、消隐时序和应用输出 |

## 开机会看到什么

![D320 的 Qt 界面预览，CarPlay 窗口显示演示设备尚未初始化](../../public/images/d320-connection.png)

上图是 1024 × 768 的 Qt 界面预览。弹窗中的“演示设备尚未初始化”表示还没有为这块设备配置身份。此时可以先按右上角 **×** 回到主页，检查触摸和画面。系统的 Wi-Fi 热点就绪后，手机才有条件继续无线连接。

## 硬件与版本

- [mCore-T113iW](../../hardware/mcore-t113i.md) 搭配 [TEST PLUS V1.1](../../hardware/test-plus-v11.md)，512 MiB DRAM、W25N02KV 256 MiB SPI NAND。
- [D320FPC2403 屏幕与转接板](../../hardware/d320fpc2403.md)，模组图纸名 `DSI_TFT_D320C2403_V11`。使用四通道 MIPI DSI、RGB888 和 GT9xx 电容触摸。
- 主板 J9 与 HDMI 方案共用。若排线接在 LT9611 上，请回到 [CarPlay 硬件选择](../../scenarios/carplay.md)。
- [R4 固定源码](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/a2e811efe6c1f811a265682213094e34eb1e22fd) 可以公开阅读。空白板还需要维护者提供成套文件，公开源码不含生成整机所需的全部输入。

## 这版验证到哪一步

R4 已在指定板型完成整机写入、首次启动和软件重启。摄像头确认 Qt 画面、24 个交替色块和本地 H.264 视频可见。R4 的手指操作、iPhone 实际投屏与重连、音频听感和独立断电冷启动尚待复验。完整数据见 [版本与实测记录](validation.md)。
