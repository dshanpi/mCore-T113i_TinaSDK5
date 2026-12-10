# R6 覆盖范围

分支基于仓库的 `feature/mcore-t113i-512m-qt5`。沿用它的 Qt、无线软件包、构建工具、源包清单和覆盖脚本。板级配置沿用 SDK 的 `dshanpi_mcorew` 路径，以便复用原板的 C906 工程。Linux 板级设备树使用 R6 发布版内容。

本次覆盖涉及双路 LVDS、面板开关时序、背光引脚、UART3 控制台、SPI NAND 分区、U-Boot 配置、Buildroot 板级配置与开机三色条。根文件系统的 post-build 钩子交叉编译绘图程序。整镜像和演示视频作为独立交付物保存。
