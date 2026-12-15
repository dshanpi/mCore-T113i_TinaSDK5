# 开发 LVDS 显示系统

本教程使用旧底板的 `feature/m238-drive-r9-lvds` 历史分支，目标为 M238HVN03.3 双路 LVDS、512 MiB SPI NAND 和 DEBUG1 / UART3。它保留了显示与 Qt 应用开发基础，不是已交付的完整工业 HMI SDK 套装。

第 1～3 节在 Linux 开发主机上获取和修改源码，构建还需要匹配的基础 SDK。第 4 节只用于已经启动的匹配板端系统；它不补足首次烧录流程。只有硬件的新用户目前可以从源码开始开发，尚无经过完整重建、烧录验证的现成安装路线。

## 1. 固定历史源码

在 Linux 开发主机上建立独立目录，避免与 TEST PLUS HDMI overlay 混用：

```sh
git clone --branch feature/m238-drive-r9-lvds \
  https://github.com/dshanpi/mCore-T113i_TinaSDK5.git mcore-lvds
cd mcore-lvds
git checkout --detach 61dee1afa1e2ab243f36af56444d52bdc6788274
git rev-parse HEAD
```

固定提交便于核对本教程引用的引脚、设备树和构建记录。需要继续修改时可在该提交创建自己的开发分支。

## 2. 核对基础 SDK 并应用 overlay

历史开发使用原厂衍生的 Tina SDK 工作副本，目标目录需要包含 `.repo` 和 `build.sh`。基础源码获取入口为 [Tina5 T113 SDK 资料页](https://forums.100ask.net/t/topic/7393)；下载后仍需按历史分支 `meta/source-manifest.xml` 核对组件，目录名或论坛标题不证明基线一致。不要叠加该页另一板型的 T113s3-Pro 扩展补丁。

为 SDK 保留原始副本，然后从 `mcore-lvds` 根目录执行：

```sh
./scripts/apply_overlay.sh /path/to/T113-tina5v1.2-sdk
cd /path/to/T113-tina5v1.2-sdk
./build.sh autoconfig -o buildroot -i t113_i -b dshanpi_mcorew -n default -k linux-5.4
./build.sh bootloader
./build.sh
./build.sh pack
```

覆盖脚本会替换对应路径并校验文件与符号链接。本分支已有完整 overlay；`patches/` 用于研究历史变化和重放校验，不需要在应用 overlay 后再重复打补丁。目标板名继续使用 `dshanpi_mcorew`，LVDS Buildroot 配置为 `sun8iw20p1_m238hvn03_nand_defconfig`。

历史文档中的常见打包名称是 `out/t113_i_linux_dshanpi_mcorew_uart0.img`；名称里的 `uart0` 不改变 DEBUG1 实际为 UART3。**从本历史分支完整编译并重新烧录整镜像尚未验证**，编译产物须作为自己的新候选逐项验收。

## 3. 修改显示与 Qt

以下路径相对历史源码根目录：

| 修改目标 | 路径 |
|---|---|
| 面板时序、双路 LVDS、背光和分区 | `overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts` |
| 启动串口 | `overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/sys_config.fex` |
| 面板开关顺序 | `overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/lcd/m238hvn03.c` |
| Qt 主页 | `overlay/buildroot/buildroot-201902/board/m238hvn03-lvds/cockpit/drive.cpp` |
| 编译与安装钩子 | 同一应用目录下的 `post-build.sh` |
| 自启动 | 同一应用目录下的 `rootfs-overlay/etc/init.d/S99m238lvds` |

历史屏参为 1920×1080、双路 RGB888、NS/VESA 映射、146 MHz 全像素时钟，水平总长 2100、垂直总长 1160，约 59.93 Hz。换屏时应按新面板资料重核时序、电源和背光，不能只修改分辨率。

Qt 使用 5.11.3 和 `linuxfb`，应用依赖 Core、Gui、Widgets、Network。已有程序可以作为界面起点；设备控制、触摸、通信协议和持续运行等产品能力需要按目标场景另行实现和验收。

## 4. 在板端分层验证

首先完成 [旧底板接线核对](wiring.md)，并确认匹配系统已经启动。以下命令在 **DEBUG1 连接的板端 Linux 串口终端**运行，先看色条和 Qt，再测试应用与外设：

```sh
cat /sys/class/disp/disp/attr/sys
/etc/init.d/S99m238lvds stop
m238-lvds-test normal
QT_QPA_PLATFORM=linuxfb QT_QUICK_BACKEND=software qt5-quickcontrols2-gallery
```

退出 Gallery 后，可使用自己的本地测试视频检查硬解与显示；将示例路径替换为实际文件：

```sh
tplayerdemo /path/to/video.mp4
```

结束测试后恢复原界面：

```sh
/etc/init.d/S99m238lvds start
```

历史 LVDS R6 的三色条、Qt 和本地视频实测不能代替新构建整镜像的启动验证，也不能代替 R9 的手机端到端验证。原始证据见 [历史分支验证说明](https://github.com/dshanpi/mCore-T113i_TinaSDK5/blob/61dee1afa1e2ab243f36af56444d52bdc6788274/meta/build-validation.md)。

后续要交付自己的系统，应固定源码和目标硬件，准备镜像、准确配套的差异 SDK、校验文件和实板结果。现有历史材料的取得范围见 [下载说明](downloads.md)。返回 [LVDS 系统概览](index.md) 可查看版本与硬件范围。
