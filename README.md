# mCore-T113i TinaSDK 5.0 差异包

本分支只包含 `t113_i / dshanpi_mcorew` 的可复现差异。将 `overlay/`
覆盖到原厂 `T113-tina5v1.2-sdk` 后，可直接选择
`t113_i-dshanpi_mcorew-buildroot` 编译。

目标硬件状态：

- T113-i、Linux 5.4、Buildroot 2019.02；
- W25N04KV 512MB SPI NAND，256MiB UBIFS 根分区；
- VI101GP351，800×1280，4-lane MIPI-DSI，86 MHz pixel clock；
- PB11/PWM2 背光，50 kHz，无屏 RESET GPIO；
- U-Boot 不初始化显示，Linux 接管屏幕；
- AIC8800D80 SDIO Wi-Fi/蓝牙、Qt 5.11.3、UART0；
- Qt Widgets、QML/Quick、Quick Controls 2、SerialPort 和 linuxfb。

## 覆盖原厂 SDK

推荐使用脚本，脚本不会删除 SDK 中的任何文件：

```sh
git clone -b feature/mcore-t113i-512m-qt5 \
  https://github.com/dshanpi/mCore-T113i_TinaSDK5.git
cd mCore-T113i_TinaSDK5
./scripts/apply_overlay.sh /path/to/T113-tina5v1.2-sdk
```

也可以直接复制：

```sh
cp -a overlay/. /path/to/T113-tina5v1.2-sdk/
./scripts/verify_overlay.sh /path/to/T113-tina5v1.2-sdk
```

校验脚本会按 `meta/overlay.sha256` 和 `meta/overlay-symlinks.tsv` 检查每个文件
及符号链接；全部通过才说明覆盖完整。

## 编译和打包

```sh
cd /path/to/T113-tina5v1.2-sdk
./build.sh autoconfig -o buildroot -i t113_i \
  -b dshanpi_mcorew -n default -k linux-5.4
./build.sh
./build.sh pack
```

也可以运行 `./build.sh config` 后交互选择同样的 `buildroot / t113_i /
dshanpi_mcorew / default / linux-5.4` 组合。不要使用 OpenWrt/Tina 的 `lunch`
命令配置本分支。

最终厂商镜像位于：

```text
out/t113_i_linux_dshanpi_mcorew_uart0.img
```

不同编译时间产生的镜像可能因时间戳等字段而哈希不同；硬件配置和生效功能应与
本分支记录的验收状态一致。

## 差异边界

本分支不包含 `out/`、编译缓存、调试截图、PDF、日志、备份，也不包含
OpenWrt/Tina 根文件系统、T113_S4/100ASK、电子纸、ST7789、LT8912、
GN101/HX8394F 等其他实验代码。
完整清单和基线 manifest 位于 `meta/`。
