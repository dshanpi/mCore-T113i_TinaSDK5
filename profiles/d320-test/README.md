# D320FPC2403 3.2 寸 DSI 显示与触摸测试

> 本页记录 R1 独立诊断程序。当前分支的设备树已更新至 R4，如需复现当时的 24 MHz 参数请查看 [R1 源码](https://github.com/dshanpi/mCore-T113i_TinaSDK5/tree/505a72e771a25b5f5540670ba3e1d3a1c9cd94f2)。要运行开机车机界面，请转到 [D320 R4 手册](https://dshanpi.github.io/mCore-T113i_TinaSDK5/systems/d320-carplay/)。

本配置用于 **mCore-T113iW + TEST PLUS V1.1 + D320FPC2403**，目标存储为 **W25N02KV 256 MiB SPI NAND**、内存 512 MiB。屏幕通过底板 **J9（30 针、0.5 mm 间距）**连接。启动后显示专用色条及触摸测试界面。

**状态（2026-12-16）：R1 已完成编译、打包、烧录和启动；用户确认完整界面、五点靶标全部变绿、轨迹跟手。显示关开重新初始化及软件重启后的自动启动通过。** 编译成功、初始化日志或 framebuffer 有像素，不能替代肉眼见到图案与手指触摸验收。最终镜像文件名、下载位置及实测结果以对应版本交付记录为准。

本次已打包候选镜像为 **147,141,632 bytes**，SHA-256：`710a4239c57b1d29f38b5e906cc9328105522c35f67168fab25299398f58701a`。这是本次实板测试的镜像标识，尚未上传 Release。DSI `trans_fast` 计数仍增长，长时间稳定性和独立断电冷启动待测；本版按调试固件交付，完整结果见 [VERIFICATION.md](VERIFICATION.md)。

本测试使用原生 DSI 屏，替换 J9 上原来的 LT9611 HDMI 模块。旧 HDMI/CarPlay 镜像的验证结果不适用于本配置；仓库中保留的 HDMI 文档是其他系统的历史记录。

## 先核对硬件

需要核心板、TEST PLUS V1.1 底板、这款屏及其配套转接板/排线、底板电源，以及用于看日志的 3.3 V 电平串口。核心板资料可从[官方硬件资料目录](https://dl.100ask.net/Hardware/MPU/mCore-T113iW/)取得；底板接线依据为 `T113i_TEST_PLUS_V11.pdf` 第 5、6 页，模块依据为用户提供的 `DSI_TFT_D320C2403_V11.pdf` 单页原理图（图内日期 2025/11/24，屏名 `D320C2403V1(MIPI) LCD`）。

下面都是**底板 J9 的电气脚号**，不是“从照片左边数”。装配时按照连接器的 1 脚标记、屏端定义和实际接触面确认；仅凭排线同为 30 针，无法判定兼容。断电后再插拔屏线。J7 是另一组 SPI LCD 接口，不是本次接屏位置。

| 底板 J9 脚号 | 信号 | 核心板 J1 焊盘 | T113i 管脚/用途 |
|---|---|---|---|
| 2 / 3 | DSI CKN / CKP | 41 / 42 | PD5 / PD4，时钟 N / P |
| 5 / 6 | DSI DN0 / DP0 | 37 / 38 | PD1 / PD0，数据 0 N / P |
| 8 / 9 | DSI DN1 / DP1 | 39 / 40 | PD3 / PD2，数据 1 N / P |
| 11 / 12 | DSI DN2 / DP2 | 43 / 44 | PD7 / PD6，数据 2 N / P |
| 14 / 15 | DSI DN3 / DP3 | 45 / 46 | PD9 / PD8，数据 3 N / P |
| 17 | LCD_RESET | 35 | PD19，屏显示控制器复位 |
| 18 | LCD_PWM | 36 | PB11 / PWM2，背光调光 |
| 19、20、21 | VCC_5V | 电源网络 | 固定 5 V |
| 23、24、25 | VCC_3V3 | 电源网络 | 固定 3.3 V，触摸供电 |
| 26 | RPI_SCL | 138 | PD20 / TWI2 SCL |
| 27 | RPI_SDA | 139 | PD21 / TWI2 SDA |
| 28 | CTP_INT | 120 | PB10，触摸中断及复位时地址选择 |
| 29 | CTP_RST | 119 | PE17，触摸控制器复位 |
| 1、4、7、10、13、16、22、30 | GND | 地网络 | 信号地 |

J9 的 31、32 是接地的连接器机械焊脚，不计入 30 根 FPC 信号。SCL/SDA 在底板有 4.7 kΩ 上拉至 3.3 V。LCD_RESET 和 CTP_RST 是两根不同信号，不能合并。

PB11 的 PWM2 复用值已与 T113i `pinctrl-sun8iw20.c` 核对，为 **mux 3**；Linux DTS 通过 `function = "pwm2"` 选择该功能。PB10 支持中断。TWI3、DMIC、I2S 等会占用相关引脚的节点在本配置中未启用；不能在后续扩展时任意复用这些脚。

串口控制台使用 UART0，PB8 为板端 TX、PB9 为板端 RX，参数 **115200、8N1、无流控**。串口模块交叉接 TX/RX 并共地，电源脚留空；不要把旧 LVDS 底板的连接器编号照搬过来。

### 模块 P1 与屏座 J1

已逐脚核对模块原理图：模块 **P1（30 针）与底板 J9 的电气脚号同号对应**，即 J9.2 接 P1.2、J9.3 接 P1.3，依此类推。原图“同底板接口镜像”是连接器布局提示，**不能据此把电气连接改成 1↔30**。排线的上下接触面仍需根据实物连接器确认；本次原理图核对不等于已经量过整根排线的通断。

下表的“模块 J1”是屏转接板的 **40 针屏座**，不是前表的核心板 J1：

| 模块 P1 / 底板 J9 | 模块 J1 屏座 | 信号 |
|---|---|---|
| 2 / 3 | 17 / 16 | CLKN / CLKP |
| 5 / 6 | 11 / 10 | D0N / D0P |
| 8 / 9 | 14 / 13 | D1N / D1P |
| 11 / 12 | 20 / 19 | D2N / D2P |
| 14 / 15 | 23 / 22 | D3N / D3P |
| 17 | 31 | LCD_RESET |
| 26 / 27 | 37 / 36 | TP_SCL / TP_SDA |
| 28 / 29 | 35 / 34 | TP_INT / TP_RST |
| 23～25（3.3 V） | 25、26 / 27、28 / 39 | IOVCC / VCC / TP_VDD |

模块 J1.30（TE）未接，与 `lcd_dsi_te=0` 一致。P1.19～21 的 **5 V 用于背光升压输入**，屏逻辑和触摸供电来自 3.3 V；不要将这两组电源混接。

背光采用模块 U1 **RY3730**：P1.18 的 `BL_PWM` 直接连接 U1.4 `EN`，R1 为 100 kΩ 下拉，路径没有反相级。因此本配置保留参考代码的正常 PWM 极性 `lcd_pwm_pol=0`，按高电平有效控制；实际亮度及占空比响应仍需上板验证。U1 输出 LEDA 接模块 J1.6/7，LEDK 接 J1.2/3，并经 R2=6.25 Ω 回地。按图中 `R=0.25/Iled` 计算，标称恒流约 **40 mA**。这里是 3.2 寸模块自身的背光电路，不使用旧 23.8 寸 LVDS 屏的 OB3350 或外置背光板参数。

模块 SCL/SDA 各有 4.7 kΩ 上拉，若与 TEST PLUS 上拉均实装，等效约 2.35 kΩ；本版触摸总线先采用 100 kHz。

## 屏幕配置与来源

参考用户指定的 A133 SDK 中 `device/config/chips/a133/configs/b6/linux-4.9/board.dts` 和 `d320fpc2403.c`。该目录另有 Linux 5.4 的其他屏配置，不能因内核版本相同就直接复制。

| 参数 | 本配置 |
|---|---|
| 驱动名 | `d320fpc2403` |
| 接口 | `lcd_if=4`，4 lane DSI，RGB888，视频模式 |
| 分辨率 / 有效尺寸 | 1024 × 768 / 64 × 48 mm |
| 标称像素时钟 | 24 MHz |
| 水平总周期 / 同步宽度 | HT 1050 / HSW 5 |
| 水平前肩 / 后肩 | HFP 10 / HBP 11；Tina 的 `lcd_hbp=16` 包含 HSW |
| 垂直总周期 / 同步宽度 | VT 796 / VSW 2 |
| 垂直前肩 / 后肩 | VFP 6 / VBP 20；Tina 的 `lcd_vbp=22` 包含 VSW |
| 标称刷新率 | 24,000,000 ÷ 1050 ÷ 796 ≈ **28.715 Hz**；不是 60 Hz 实测值 |
| TE / EoTP | 均关闭；不依赖外接 TE 引脚 |
| 背光 | PWM2，50 kHz，极性 0，初始亮度值 50（量程 0～255） |

设备树见 [board.dts](../../overlay/device/config/chips/t113_i/configs/dshanpi_mcorew/linux-5.4/board.dts)，驱动见 [d320fpc2403.c](../../overlay/kernel/linux-5.4/drivers/video/fbdev/sunxi/disp2/disp/lcd/d320fpc2403.c)。初始化表中 32 条实际 DCS 命令及载荷已与 A133 参考逐项比对一致；修正了参考代码延时项的编码，Sleep Out 后等待 120 ms、Display On 后等待 20 ms。

显示启动顺序为：配置 DSI 管脚 → 等待 50 ms → PD19 高 5 ms、低 10 ms、高 120 ms → 开 DSI 时钟并发送初始化命令 → 开 TCON → 开背光。J9 电源轨由硬件固定供电，驱动不虚构 GPIO 电源开关。U-Boot 的 DISP、LCD0 和 PWM2 已禁用，由 Linux 初始化这块屏。

这些参数表示采用了供应方参考初始化；面板是否已接收命令以及 PHY 实际时钟是否正确，仍需本版实板日志和显示结果确认。

## 触摸配置

使用 T113 SDK 自带 `gt9xxnew`，设备树匹配 `allwinner,goodix`，位于 TWI2、7 位地址 `0x5d`、总线速率 100 kHz。`ctp-supply` 指向固定 3.3 V regulator；电压属性 `ctp_power_ldo_vol=3300` 的单位为 mV。驱动复位时用 PB10 低电平选择 `0x5d`，PE17 负责复位，然后将 PB10 转为输入中断。

保留 `GTP_DRIVER_SEND_CFG=0`、`GTP_AUTO_UPDATE=0`，首次启动不向触摸芯片灌入 A133 示例头文件的其他屏配置或固件。当前使用原厂 MT Type A 上报，测试程序同时兼容 MT Type B 和传统单点协议。

`ctp_screen_max_x/y=1024/768` **不能单独证明触摸范围正确**：关闭 SEND_CFG 后，驱动从控制器读取原始范围。测试界面显示 evdev 原始范围和 RAW 坐标，并将它线性映射到画面；映射成功也不替代四角与中心实测。原厂驱动申请下降沿中断，实测还要核对芯片保存的触发模式及中断计数，不能把 `GPIO_ACTIVE_HIGH` 当成中断边沿设置。

## 启动后怎样测试

烧入明确标注该硬件组合的测试镜像后，保留独立电源并启动。进入 Linux 后，`S99d320-test` 自动运行 `/usr/bin/d320-fb-test`，无需手动输入刷屏命令。U-Boot 阶段不显示 Logo。

画面应显示 `D320FPC2403 1024X768 DISPLAY + TOUCH TEST`、八色条、网格、五个靶标及底部按钮。按以下顺序验收：

1. 检查整幅画面完整、稳定、无错色和滚动，八色条可区分。
2. 依次点击四角和中心的五个靶标；实际命中后相应靶标变绿。
3. 在网格内连续拖动，确认轨迹跟随手指，抬手后状态变为 `UP`。
4. 点击 `SWITCH BARS / CHECKER` 切换色条/棋盘；点击 `CLEAR / RESET` 清除轨迹、命中状态和接触次数。
5. 冷启动后重复一次，记录画面与触摸是否均能自动恢复。

程序仅消费真实 evdev 事件，不注入触摸。它绘制每帧的第一个有效触点；`CONTACTS` 是累计接触次数，不是多点数量或多点触摸验收。程序未检测到触摸设备时仍显示色条，并每两秒重新查找一次。

## 板端日志与故障定位

以下命令在**板子的串口 Linux shell**执行：

```sh
cat /etc/t113-test-release
cat /run/d320-test/test.log
dmesg | grep -Ei 'D320|DSI|goodix|gt9|ctp|regulator|pwm'
cat /proc/bus/input/devices
cat /proc/interrupts
cat /sys/class/disp/disp/attr/sys
```

测试日志中的 `DISPLAY_READY 1024x768` 表示程序已映射 framebuffer；`TOUCH_READY` 表示已打开触摸输入设备；手指动作应产生 `TOUCH_DOWN`、`TOUCH_MOVE`、`TOUCH_UP`，点击靶标产生 `TARGET_HIT`。只有这些日志、没有实际画面或手指响应，不算验收通过。`[D320] initialization complete` 表示驱动命令发送流程完成，也不等于屏幕已显示。

| 停在哪里 | 下一步 |
|---|---|
| 完全没有串口启动日志 | 先检查独立供电、UART0 接线及启动介质；此时不要只改屏参 |
| 没有 `/dev/fb0`，或日志提示 framebuffer 格式不支持 | 查本次实际加载的内核/DTB、`d320fpc2403` 注册及 DISP 日志；不要套用旧 HDMI 镜像的参数 |
| 有 `DISPLAY_READY`，屏仍黑 | 先核对 J9 电源、排线接触面、PD19 复位和 PWM，再核对初始化、DSI PHY/时钟；应用写入内存不能证明链路已通 |
| 色条正常，显示 `WAITING FOR INPUT DEVICE` | 查 `0x5d` 是否 probe、3.3 V、SCL/SDA、PB10/PE17；根据 I2C 错误定位，避免同时启动第二个触摸驱动 |
| 有 `TOUCH_READY`，手指动作无事件 | 对照触摸前后 `/proc/interrupts`；核对 IRQ 模式、PB10 实际连接和控制器状态 |
| 触摸有事件但反向、交换或边缘偏差 | 保存 RAW/evdev 范围和实点位置，再调整轴方向或控制器配置；不要只凭界面缩放判断校准完成 |

手动控制测试程序：

```sh
/etc/init.d/S99d320-test stop
/etc/init.d/S99d320-test start
/etc/init.d/S99d320-test restart
```

日志位于 `/run`，重启后不保留。需要记录时先从串口保存；不要把运行板的身份文件或配对数据打包到公开 SDK。

## 此目录怎样用于构建

`d320-fb-test.c` 是无 Qt 依赖的 framebuffer/evdev 程序；`S99d320-test` 是开机脚本；`build-rootfs.sh` 将程序加入归档的干净根文件系统，并移除 HDMI、CarPlay 演示入口及本测试不需要的无线/媒体启动项。

`build-rootfs.sh` **不是完整 SDK 一键构建脚本**。它需要已有的干净 rootfs tar、匹配的 ARM 工具链和 `mkfs.ubifs`；还必须单独构建并打包本分支内核、设备树和 U-Boot。该脚本仅面向这里的 W25N02KV 分区布局，不能用来生成任意 NAND 容量的镜像。完整可复现命令和固定源码版本由该版镜像交付记录提供。

基础 SDK 的公开下载入口为[百问网 Tina5 SDK 论坛帖](https://forums.100ask.net/t/topic/7393)。使用配套差异代码前核对基础 SDK 版本；不要把仓库保留的旧 LVDS `patches/series` 再叠加到本 DSI overlay 上。
