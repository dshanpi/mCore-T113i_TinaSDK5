# R5 专用测试固件（2026-12-14）

目标为 TEST PLUS V1.1 / T113i / 512 MiB DRAM / W25N02KV 256 MiB SPI NAND / LT9611。本次发布文件保存在本地交付目录，未上传镜像到仓库。

固件名：`T113i_TEST_PLUS_HDMI_CarPlay_R5_TEST.img`

大小：146,904,064 字节

SHA-256：`76c1dab372a65c950e90c212e01e3d9608dd7730f3d690c441266b3a45f20b07`

镜像基于 R4 的打包组件，仅替换 UBIFS rootfs 和它的校验项；boot0、U-Boot 包、内核、设备树、环境、分区表逐字节不变。rootfs 为 241 个 LEB，上限 375，所在分区 380 LEB。它是 Allwinner IMAGEWTY SPI NAND 整机烧录包，不是 raw SD 镜像，未验收 TF 启动卡。

`S98test-mode` 只在 `/etc/t113-test-mode` 存在时开启 ADB 与随机口令的 5 GHz 测试热点；普通 overlay 默认不带此标记。`t113-test status|bars|normal|audio` 提供有限的状态、色条、正常画面恢复和左右声道测试。声卡运行中会拒绝抢占声道测试。启动界面、功放路由和真实接收程序均已包含。

构建入口是 `scripts/build_test_rootfs.sh CLEAN_ROOT NEW_OUTPUT WIRELESS_OUTPUT`，须提供 `HOST_DIR` 和 `MKFS_UBIFS`，在隔离的 root 构建环境运行。它拒绝带产品身份、配对库或运行历史的基础 rootfs；应用 overlay 和 post-build 后生成 UBIFS。全志镜像使用既有 R4 pack_out 的副本，替换 `rootfs-ubifs.fex`，保留原 boot.fex，运行 SDK 的 `dragon image.cfg sys_partition.fex` 重打包，并验证只有 rootfs 及校验项发生变化。

按 2369 个 rootfs 常规文件检查，本地产品身份原始字节、Base64 与十六进制内容匹配数为 0；未包含产品身份目录或蓝牙配对库。完整 CarPlay 测试需烧录后从本地独立安装自有身份，重新配对手机。固件分发包附有操作步骤。

已完成组件、镜像格式、分区容量、校验项及敏感材料排除检查；本轮新整机镜像尚未刷入实板、未做冷启动验收。软件音乐和画面功能的先前实测见 [备份记录](../meta/carplay-20261214.md)。

交付归档的结构、版本区别、校验方式和首次启动检查见 [系统交付与恢复](delivery-r5.md)。镜像配置提交为 `5bdfbf7d06ebcf015ed5221afa716d90ad8987df`；其接收端和 Qt 是重新编译的产物，与当前实板运行的 R2 应用增量备份不逐字节相同。完整 SDK 全量构建、此镜像重刷及冷启动均待验收。
