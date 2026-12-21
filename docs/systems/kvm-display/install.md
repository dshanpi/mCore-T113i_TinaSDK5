# 把 KVM Display R2 写入 SPI NAND

仅适用 **TEST PLUS V1.1、mCore-T113iW、512 MiB DRAM、W25N02KV 256 MiB SPI NAND 和 D320**。若已装 R2，直接[检查启动](quickstart.md)。本页为待上板验证的 R2 烧录步骤。

**整机写入会覆盖已有系统和用户数据。** 开始前在现场备份可恢复的原镜像、设备身份、配对资料和用户分区。没有可靠备份、NAND 容量不同、使用 LT9611 或 LVDS 时，请停在这里。

## 1. 在电脑准备镜像和工具

1. 按[接线页](wiring.md)核对屏幕、供电、USB 和串口。取出启动 TF 卡，避免复位后从别的介质启动。
2. [下载并校验 R2 镜像](downloads.md)。选择 `T113i_D320_KVM_Display_R2.img`。这是全志 IMAGEWTY 整机包，不能用 `dd` 直接写卡。
3. 安装[LYNX Imager](https://github.com/dshanpi/lynx-imager/releases)及其对应的 USB 下载驱动。将电脑的数据线接到 USB3，接通配套 12 V 电源并打开 SW3。调试串口使用 UART0，115200、8N1、无流控。

## 2. 进入 FEL，核对唯一目标

按住右侧 **FEL1**，短按并松开 **AP_RST1 / RESET**，再松开 FEL1。观察 LYNX 的下载设备列表。只有电脑识别到这块板的 FEL 设备才继续。若没有设备，检查数据线、USB3、驱动和电源后重试。能看到串口日志并不表示已进入 FEL。

## 3. 写入并启动

1. 选择实际连接的 T113i 下载设备和匹配 **SPI NAND 256 MiB** 的产品项。先前 D320 工具中显示为 `T113-Pro · SPI NAND`，仍须核对本板型号与介质。若设备列表有多个目标，请先断开其他下载设备。
2. 在工具中选取已校验的 R2 镜像，确认目标后开始烧录。等到工具明确报告完成，过程中不得断电或拔线。失败时保留错误信息，先核对介质、USB 数据线和镜像摘要。
3. 确认 FEL 已松开，等板子从 NAND 启动。若写入已完成但仍在下载模式，再短按一次 RESET。用授权的本地控制台进入 T113i 的 root Shell，运行 `kvm-display inspect` 并核实 R2 版本。新系统未导入身份时应显示 `Ready to pair`。

若出现旧界面或命令不存在，先核对启动介质、镜像文件名和下载目标。版本正确时进入[本地自检](quickstart.md)，本阶段不需要 A133 在线。
