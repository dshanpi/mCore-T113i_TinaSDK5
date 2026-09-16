# 差异范围

## 纳入

- `dshanpi_mcorew` 的设备、Buildroot 和 C906 板级目录；
- VI101GP351 的 Linux 显示驱动、DSI 时序修复及 PWM2 支持；
- AIC8800D80 内核驱动、固件和 Buildroot rootfs 启动配置；
- Qt 5.11.3/GCC9、离线源码包及 W25N04KV 512MB SPI NAND 分区；
- 原厂 SDK 中为完成同一构建链所需的 host tar 替换。

## 排除

- OpenWrt/Tina rootfs、T113/T113_S4/100ASK 和其他 EVB 板卡修改；
- EPD、ST7789、LT8912、GN101/HX8394F 及禁用的触摸实验；
- `out/`、下载目录中的展开源码仓库、编译缓存、备份、日志和硬件资料；
- OpenixCLI、serial_agent 等开发机调试工具。

overlay 不执行删除操作；其功能结果以 `t113_i-dshanpi_mcorew-buildroot` 的完整构建和
最终镜像审计为准。
