# 从 M238 双路 LVDS 换到 LT9611 HDMI

> 本文保留旧 LVDS/迁移阶段记录。当前 TEST PLUS HDMI、真实无线 CarPlay 和功放音频状态以 [系统 README](../README.md) 与 [无线文档](wireless.md) 为准。

本分支留存 **2026-12-07 底板 + M238HVN03.3 的 R9**。新板原理图、LT9611 模块版本和接线还未确认，当前没有针对新板写入任何引脚、桥接芯片寄存器或显示时序。请勿直接给新底板烧录旧板镜像。

## 从哪些文件开始

| 范围 | 当前实现 | 换板处理 |
| --- | --- | --- |
| 车机与投屏 | [Qt 界面](../overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/cockpit/drive.cpp)、[协议入口](../overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/projection.cpp)、[CarLife](../overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/projection-carlife.h)、[电脑转发](../scripts/projection_bridge.py) | 保留协议、视频分包、UI 资源和测试。界面固定 1920×1080，若 HDMI 输出其他分辨率需处理缩放与触摸映射 |
| 多媒体 | [输出层](../overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/projection-output.h)、[构建钩子](../overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/post-build.sh) | AWStreamPlayer 使用厂商显示层，ALSA 使用 default。更换显示栈后重验视频层、颜色、窗口及音频路由。HDMI 音频还需核对模块 I²S 输入和板端时钟 |
| 启动脚本 | [S99m238lvds](../overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/rootfs-overlay/etc/init.d/S99m238lvds)、[控制命令](../overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/rootfs-overlay/usr/bin/m238-control) | 启动脚本使用 linuxfb 和 /dev/fb0，并调用 m238-lvds-test。电脑临时部署也调用该工具。换板先确认 fb0、色条接口和图层，移除没有对应硬件的旧板调用 |
| 板级配置 | [board.dts](../overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts)、[config-5.4](../overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/config-5.4)、[启动配置](../overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/sys_config.fex) | 核实模块供电、I²C、复位、IRQ、MIPI DSI 引脚与通道。按新板重审 UART3、USB Host/Device、SPI NAND、SDIO 和 GPIO 冲突。板级 DTS 有多段覆盖，应以生成的 DTB 为准 |
| LVDS 专用改动 | [面板驱动](../overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/lcd/m238hvn03.c)、[PHY](../overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/de/lowlevel_v2x/de_dsi.c) | 旧板独占 PD0～PD19，禁用 SPI1，PD22/PWM7 用于背光。新板重新核对 CPU 调压及 PD22 用途。不要照搬 M238 的 146 MHz、双路 LVDS 和背光时序。de_dsi.c 中的 lvds_combphy_open 修改针对 LVDS |

## SDK 中已有的 LT9611 参考

在本次使用的 TinaSDK 5.1.2 Linux 5.4 源码中，`kernel/linux-5.4/drivers/gpu/drm/bridge/lt9611.c` 是 DRM bridge，Kconfig 项为 `CONFIG_DRM_LONTIUM_LT9611`。原完整 SDK 包含这个文件，差异仓库中没有重复收录。检查到的编译配置为 `CONFIG_DISP2_SUNXI=y` 和 `# CONFIG_DRM is not set`。在现有 DISP2 下仅增加一个 I²C 节点无法建立 DRM bridge 与 DSI host 的绑定。

该 SDK 版本的驱动匹配 `lt,lt9611`，解析主 DSI 端口 1、可选端口 2，并使用 reset GPIO、可选 enable GPIO、vdd、vcc 和 I²C 客户端 IRQ。驱动注册 DSI 设备时选择四条数据线，RGB888，Video Sync Pulse 和 HSE。模式表含 1080p60 单口四通道项。以上是这份驱动的实现，模块实际接线和可用模式待新板确认。仓库其他分支中的 LT8912B 配置不能直接用作 LT9611 初始化。

优先评估保留 DISP2 并接入 DSI 输出和模块初始化，以复用原 Qt、CedarX 与 fb0 路径。如果模块带自初始化 MCU，先确认控制权，避免两端重复配置。选择 DRM 时应先确认 T113-i 的 DRM/KMS、DSI host、bridge 和显示层均能配合，再验证应用和硬解链路。

## 收到新板后的核对顺序

1. 核对模块丝印及具体后缀、是否带 MCU、供电电压与上电顺序、复位和使能有效电平、I²C 地址与上拉电压、IRQ/HPD、HDMI 5 V 和 DDC。
2. 将 DSI CLK±、D0～D3± 逐对从核心板焊盘对到桥接模块，记录 lane 顺序、极性、端口数和共用外设。确认可用带宽、输出像素时钟和接收端 EDID。
3. 保留串口可调试启动，先验证 I²C 芯片 ID 或模块 MCU 状态，再查 DSI 时钟和锁定、HDMI 热插拔、EDID 和测试图。
4. 分别检查 fb0、Qt、局部色条、CedarX 本地视频和投屏。HDMI 刷新率、实际收到的视频帧率与解码显示帧率应分开记录。

建议在此分支基础上另开新板分支，先用 `git diff bf5d11a..dd75e65 -- overlay` 审查 R6 板级差异，再保留需要的应用部分。若从新板已有 SDK 起步，参考 [分层补丁](../patches/README.md) 选择性移植，避免把旧板启动参数、分区表和复用设置整套覆盖过去。
