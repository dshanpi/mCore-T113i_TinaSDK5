# M238 双路 LVDS 与 Dshan Drive R9 覆盖范围

分支基于仓库的 `feature/mcore-t113i-512m-qt5`。沿用它的 Qt、无线软件包、构建工具、源包清单和覆盖脚本。板级配置沿用 SDK 的 `dshanpi_mcorew` 路径，以便复用原板的 C906 工程。Linux 板级设备树使用 R6 发布版内容。

R6 覆盖双路 LVDS、面板开关时序、背光引脚、UART3 控制台、SPI NAND 分区、U-Boot 配置、Buildroot 板级配置与三色条。R9 的 post-build 钩子编译绘图程序、Qt 主页及投屏接收程序，启动脚本改为运行 Qt 主页。默认清单含 247 个常规文件及 1 个符号链接。

可选 1080p60 试验保存在 [补丁目录](../patches/README.md)。整机镜像、测试视频、私有连接配置及编译输出不属于本次提交。未来 LT9611 底板单独适配。
