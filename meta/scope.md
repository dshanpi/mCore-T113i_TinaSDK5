# TEST PLUS HDMI 与无线 CarPlay 覆盖范围

当前分支为 `feature/1080p-hdmi-display`。目标是 T113i 核心板、TEST PLUS V1.1、512 MiB DRAM、W25N02KV 256 MiB SPI NAND、HDMI_LT9611_V10。SDK 板名继续使用 `dshanpi_mcorew`，程序目录继续使用 `m238hvn03-lvds`，这些路径名不代表当前显示接口仍为 LVDS。

覆盖内容包含：NAND 型号与保守 SPI 时序、UART0 控制台、DSI/LT9611 初始化与设备树、Qt 主页、AIC8800 无线发现与连接、真实 CarPlay 视频和模拟触摸、板载功放音频及构建脚本。确切文件数量和权限以同目录三个 overlay 清单为准。

旧 LVDS 适配保留在历史提交及 `feature/m238-drive-r9-lvds` 分支；`patches/series` 是旧 LVDS 重放序列，不适用于从当前 HDMI overlay 再次重放。旧教程保留供对照，当前行为以根 README 与 `docs/wireless.md` 为准。

公开备份仅含差异源码、资源和脱敏验证记录。认证材料、设备配对库、热点口令、原始手机截图与日志、实板根文件系统、完整镜像和编译成品不纳入本次 Git 提交。运行程序的白名单本地备份独立保存；尚未重新制作包含此次 CarPlay 改动的完整镜像。
