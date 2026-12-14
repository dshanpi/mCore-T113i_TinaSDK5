# R6-DEMO：TEST PLUS 开机无线 CarPlay 演示

目标硬件同 R5：T113i / TEST PLUS V1.1 / W25N02KV 256 MiB SPI NAND / LT9611 HDMI。该配置面向当前演示板；真实手机认证仍需在本地独立配置设备身份，身份材料不进入公开源码、构建环境或镜像。

## 开机流程

1. 原有 HDMI 桥片、音频和无线驱动初始化保持不变。
2. `S98test-mode` 识别 `/etc/t113-demo-mode`，等待 wlan0、hci0，开启蓝牙并最多尝试三次启动 5 GHz 热点。超时或失败写入状态，由界面给出提示。
3. Qt 自动进入 CarPlay 页面，开启 5 分钟发现窗口；在 iPhone 的 CarPlay 设置中选择 T113i-Drive，核对数字并在两端确认。
4. 由真实连接状态显示等待、认证、无线接续与视频接收；未初始化设备不会显示已可使用完整 CarPlay。
5. 发现窗口结束后可点“重新开启蓝牙发现”，或通过 `m238-control carplay` 再次进入页面。重开只改变发现状态，不重启正在工作的媒体接收端；配对码确认优先于重开请求。

R6-DEMO 不默认打开 ADB。串口维护时可临时执行 `m238-adb`；重新启动后仍由演示配置决定默认行为。关闭 ADB 不是硬件防提取措施。Qt 的本地鼠标/键盘操作与 CarPlay 触摸事件不同，手机画布仍使用现有模拟输入入口。

## 构建

在已准备好工具链与固定版本接收端输出的隔离构建目录中，设置 `HOST_DIR`、`MKFS_UBIFS` 和准确的 `T113_SOURCE_REVISION` 后运行：

```sh
sudo env HOST_DIR="$HOST_DIR" MKFS_UBIFS="$MKFS_UBIFS" \
  T113_SOURCE_REVISION="$T113_SOURCE_REVISION" T113_TEST_VARIANT=R6-DEMO \
  bash scripts/build_test_rootfs.sh CLEAN_ROOT NEW_OUTPUT WIRELESS_OUTPUT
```

`CLEAN_ROOT` 不得包含产品身份、配对数据库或 R5 的 `/etc/t113-test-mode`。该脚本生成 UBIFS；使用已验证的 R4/R5打包组件副本，只替换 rootfs 及对应校验项，形成独立 IMAGEWTY 整机烧录文件。boot0、U-Boot、内核、设备树和分区表需逐字节核验保持一致。

## 身份与保护边界

用户选择先完成当前板开机演示，私钥继续本地独立保管，强保护另做。当前接收程序将私钥载入 Linux 用户态，不能宣称私钥不可提取；本配置也不阻止其他板烧写镜像。未来要保护私钥不可导出，需要经过验证的安全启动链和 TEE/安全芯片内部签名方案，不能只做 SID 比较或隐藏文件。

公开镜像不包含设备身份或手机配对数据。当前演示板在烧录后由本地维护工具独立恢复这些数据；后续正常开机无需再手工复制。未初始化的新板仅能显示界面、热点与蓝牙发现，不能建立完整 CarPlay。

## 验证记录

本提交包含启动及界面改动；具体镜像哈希、烧录、重启和真实手机结果由后续验证记录更新。不得将 R2 上的既有音视频结果当作 R6 整机验收。
