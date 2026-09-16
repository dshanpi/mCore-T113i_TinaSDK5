# 构建验收记录

验收日期：2026-09-16

## 验收方法

将本分支的 `overlay/` 应用到一份独立的、由原厂
`T113-tina5v1.2-sdk` 派生的基线快照中，然后执行：

```sh
./build.sh autoconfig -o buildroot -i t113_i \
  -b dshanpi_mcorew -n default -k linux-5.4
./build.sh clean
./build.sh
./build.sh pack
```

`./build.sh` 和 `./build.sh pack` 均成功退出。该验收基线是已有的原厂派生快照，
不是重新下载并校验过的原厂发布压缩包。

## 生效配置

- 构建系统：Buildroot 2019.02，Linux 5.4.61；
- Buildroot defconfig：`sun8iw20p1_t113_i_512m_qt5_defconfig`；
- 板卡：`t113_i / dshanpi_mcorew`；
- 根文件系统：UBIFS，rootfs 分区 525168 个 512-byte 扇区（约 256 MiB）；
- Qt：5.11.3，包含 Core、Gui、Widgets、QML/Quick、Quick Controls 2、
  SerialPort 和 linuxfb 平台插件；
- 无线：AIC8800D80 固件，以及 `aic8800_bsp.ko`、`aic8800_btlpm.ko`、
  `aic8800_fdrv.ko`；
- 显示：800x1280、4-lane MIPI-DSI、86 MHz、PWM2/PB11 50 kHz，
  Linux 面板驱动 `tft800x1280`；
- U-Boot：UART0、SPI NAND/UBIFS，未启用 U-Boot 显示初始化。

## 产物记录

- 厂商镜像：`out/t113_i_linux_dshanpi_mcorew_uart0.img`
  - 大小：138872832 bytes
  - SHA-256：`0acfba4e7ad17580c999e40239bb494bc99d7e75f062c00871d1849bbc6c3d78`
- UBIFS rootfs：`out/t113_i/dshanpi_mcorew/buildroot/rootfs.ubifs`
  - 大小：53673984 bytes
  - SHA-256：`9fb2d9f8503b7aa49d15ca036ac4d9122b0de582d161272d7eaaa05c9b8d498b`

厂商打包脚本同时生成了一个未被最终固件采用的 ext4 中间产物，并输出了
`can not found kernel.its` 提示；实际打包日志确认载入的是
`rootfs-ubifs.fex`，随后 `Dragon execute image.cfg SUCCESS` 并正常完成镜像打包。
镜像哈希可能因厂商工具写入时间戳而在以后重新构建时变化。
