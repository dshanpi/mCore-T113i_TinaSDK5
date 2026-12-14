# 验证说明

当前 TEST PLUS HDMI 与真实 CarPlay 的结果见 [2026-12-14 记录](carplay-20261214.md)。以下 R9/R6 内容是旧 LVDS 阶段历史，不表示当前 HDMI 分支状态。

## R9 代码与补丁

2026-12-14，按 [补丁顺序](../patches/README.md) 从 bf5d11a 重放至 0c418a6，并独立校验可选 0005。每步 Git 树均与记录一致。Linux 隔离目录中的 overlay 校验、DTB 编译、U-Boot 配置比对和两版接收端模拟协议测试均通过。默认版与 60 fps 试验版分别交叉编译，后者可逆向撤销。

| 文件 | SHA-256 |
| --- | --- |
| R9 m238-drive | `13f4284802067ff87465ff77c7e7d16ccbbf11dff3f12d50955d9235ff7c143a` |
| R9 m238-projection | `cdd7276b52d8c221d3fe8231d011bfb1f2a335e2956cf8ef9ab52aaaccdd7c20` |
| 应用 0005 后的 m238-projection | `3da68f47747807225c947883da87f87755b44a52fdfbaafec747d94e7847646e` |

R9 的 [镜像和测试记录](../docs/drive.md) 来自 R6 基础镜像重新封装。Qt 界面为 QEMU ARM 离屏验证。尚未验证 R9 实板启动、手机端到端投屏或 LT9611。

## R6 实板与构建记录

2026-12-09，R6 原始成品经 SPI NAND 启动，检查了 Qt 和 1080p60 H.264 画面。NAND 启动卷读回的前 5203968 字节与成品镜像 boot.fex 相同，SHA256 为 `c0d2d2aca0d0ed651013cc8671072b7bc98c2ff43b47a1025271391c5c1f2d53`。视频稳态抽样约 60.02 fps。次日上午循环任务报告进入第 915 轮后按设定时间退出。

2026-12-10，从同一实板读回 pinctrl 和 GPIO 分配。README 标注的 J3、U15 脚号来自底板 PCB 铜线和焊盘对照，Linux 复用名来自运行系统。完整编译及重新烧录本分支生成的整镜像尚未验证。

本分支已在 Ubuntu 虚拟机用仓库的 apply_overlay.sh 做隔离覆盖测试，237 个常规文件和 1 个符号链接全部通过校验。从覆盖结果编译的设备树 SHA256 为 `a447b82b617d58a3408b3fe055953a46f2d2a1ff83879e773d31c55032e74436`，与实测 R6 镜像内嵌 DTB 一致。运行 Buildroot post-build 脚本所得绘图程序与板上二进制 SHA256 相同。用 SDK 的 Kconfig 展开 U-Boot defconfig，全部配置项与 R6 使用的 U-Boot 配置逐项一致。
