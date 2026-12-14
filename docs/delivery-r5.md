# TEST PLUS HDMI / CarPlay R5 系统交付与恢复

整理日期：2026-12-14。目标为 mCore-T113iW + TEST PLUS V1.1、512 MiB DRAM、W25N02KV 256 MiB SPI NAND、HDMI_LT9611_V10。适用于本次 HDMI 硬件，不适用于旧 M238 LVDS 底板或 128 MiB NAND。

## 版本对应

| 内容 | 版本与用途 | 验证状态 |
|---|---|---|
| 当前实板 | R2 基础系统 + 2026-12-14 应用增量 | 已确认 CarPlay 画面稳定、模拟点击/滑动、底板音乐连续；本轮整理未重启、未写板 |
| R5-TEST 整机镜像 | `T113i_TEST_PLUS_HDMI_CarPlay_R5_TEST.img`，配置提交 `5bdfbf7d06ebcf015ed5221afa716d90ad8987df` | 已核对格式、组件、容量、校验及身份材料排除；尚未重刷和冷启动 |
| R2 运行程序备份 | 12 个白名单程序、库、字体和启动脚本，对应 `99c6bec` 备份记录 | 与原备份清单逐字节一致，只用于同一 R2 系统的应用恢复 |
| 源码快照 / bundle | 包内 `delivery.json` 记录准确提交；含 R5 配置及交付文档 | 独立保存，可离线恢复仓库；不是完整 Tina SDK |

R5 使用重新编译的接收端和 Qt，不能将旧实板运行结果直接视作 R5 整机验收。镜像内 `/etc/t113-test-release` 保留构建时的 `99c6bec + R5 diagnostic profile` 标签；完整配置提交以随包 `source-revision.json` 为准。后续仅整理文档时镜像字节及其 SHA256 不变。

| 程序 | 当前 R2 实板 / 运行备份 SHA256 | R5 镜像 SHA256 |
|---|---|---|
| t113-wireless | `c5ae909520951ea821b75c05a52e3836ebb8e529e4799e355e52499ff2504965` | `5038cf27c83fe90eca81ff8abf53798803397aaa2756f9fe884b387ae189dbad` |
| m238-drive | `35fe303981b2dfc8ffc6689104904cb7bdc7db23a6d21efcc1ff46d5dd3cb6f3` | `acc5947cf21f6a6663ba681cd03a6b8265cdb35067e83f8fe2e0644d072af847` |

## 完整交付目录

```text
T113i-HDMI-CarPlay-R5-DELIVERY-20261214/
  README.md                     使用入口
  firmware/                     R5 IMG、使用说明、原组件核验与配置提交
  source/source.zip             本分支完整差异仓库快照
  source/source.bundle          本分支 Git 历史，可离线恢复
  source/hdmi-carplay.patch      从 61dee1a LVDS 迁移基线到当前提交的差异
  runtime-r2/                   已实测 R2 应用白名单归档、清单和说明
  docs/                         烧录后检查与功能边界
  verification/                 本轮只读板端核对、归档排除检查结果
  delivery.json                 各版本对应及交付状态
  verify_release.py             只读 SHA256 与完整性检查
  SHA256SUMS                    包中所有文件的校验（不包含自身）
```

发布包不含证书、私钥、BlueZ 配对数据库、热点口令和手机原始日志。源码归档也不包含这些材料。身份材料在原本地目录独立保管。不能通过导出当前整机根目录来制作可公开镜像。

解压后，在该目录运行 Python 3：

```sh
python verify_release.py .
```

只有完整校验通过后才使用镜像；此检查确认文件完整性，不替代硬件适配检查或固件签名。镜像 SHA256 固定为 `76c1dab372a65c950e90c212e01e3d9608dd7730f3d690c441266b3a45f20b07`，大小 146,904,064 字节。

## 烧录与首次启动

1. 独立备份设备身份和需要保留的 UDISK 文件。R5 沿用 R4 的较大 rootfs 分区布局，重刷可能清空原数据。
2. 接好 LT9611 的 DSI 与控制连接、HDMI、J4/J5 喇叭及正常电源。串口 UART0：PB8 TX、PB9 RX，115200 8N1，3.3 V 电平；转串口只接 GND、TX、RX。
3. USB 下载口连电脑，按住 FEL，短按 RESET，松开 FEL。在 LYNX / 兼容全志工具中核对目标 NAND **W25N02KV / EF AA 22 / 256 MiB**，选择 `firmware/` 下的 R5 IMG 烧录。
4. 完成后正常复位。它是 IMAGEWTY SPI NAND 整机包，不能作为 raw SD 镜像直接写 TF 卡；PhoenixCard 启动卡模式尚未验收。
5. 首次启动检查 HDMI Qt、ADB `T113PLUS`、测试热点和串口启动日志。R5 测试模式默认开启 ADB 与 5 GHz 测试热点；普通 overlay 不带该默认行为。
6. 本地按随包使用说明恢复自有身份，再核对配对码、重新配对。未装身份时，能看到 Qt / 热点 / 蓝牙设备不等于已经能进行完整 CarPlay。

串口/USB 可能造成反向供电，独立冷启动验收应断开串口和下载 USB 的供电路径，确认电源确实掉电后再上电。仅下发电源关指令不能当作已完成冷启动。

## 烧录后验收单（本次均未替新镜像勾选）

| 检查 | 操作与通过条件 | R5 状态 |
|---|---|---|
| 启动与 NAND | 正常到达 shell，容量与型号正确，无异常坏块/UBI 挂载错误 | 待测 |
| 版本 | `cat /etc/t113-test-release`，核对程序 SHA256 与镜像报告 | 待测 |
| HDMI | `t113-test status`；`t113-test bars` 看色条，结束执行 `t113-test normal` | 待测 |
| 本地音频 | 先暂停音乐；`t113-test audio`，左 440 Hz、右 660 Hz，确认两侧输出 | 待测 |
| 独立协议自检 | `t113-protocol-selftest`，结果无失败 | 待测 |
| 手机会话 | 本地安装身份后，完成发现、双端数字确认、Wi-Fi 接续和真实画面 | 待测 |
| 交互与音乐 | 点击需按下/抬起成对；音乐连续，音频 errors/xruns/dropped 不增长 | 待测 |
| 断开再连接 | 手机离开/返回、重新进入 CarPlay 后恢复画面与声音 | 待测 |
| 独立冷启动 | 脱离串口与 USB 反向供电，重新加电后再次完成以上基本检查 | 待测 |

HDMI 显示刷新约 59.8 Hz，不代表无线 CarPlay 已验收 1080p60；接收端请求 30 fps。此前音频 4500 帧窗口计数为零不等于长期零丢帧保证。HDMI 音频、麦克风/Siri、多流混音、实体鼠标映射及全部底板外设尚未验收。

蓝牙发现窗口约 5 分钟。R5 中超时后的发现进程仍驻留，仅重新进入 CarPlay 页面不能保证重新开放发现。无活动手机会话时，可按源码行为尝试 `/etc/init.d/S99m238lvds restart` 重建 Qt 和发现子进程；会暂时中断界面和蓝牙服务，本轮尚未实板验证该恢复动作。

## 离线源码与应用恢复

```sh
git clone -b feature/1080p-hdmi-display source/source.bundle restored-repo
cd restored-repo
git log -1 --oneline
```

在 Linux 下恢复完整 Tina SDK 后，按 README 应用 overlay，并用固定 AllPlay 提交构建接收端及 FAAD2/Opus 依赖。`source.zip` 是差异仓库快照；`source.bundle` 是 Git 历史备份，两者都不是包含所有工具链与第三方源码的离线 Tina SDK。`hdmi-carplay.patch` 仅可对照指定 `61dee1a` 仓库基线使用，不直接套到任意 SDK。

`runtime-r2/runtime.zip` 只恢复原 R2 基础系统上的 12 个白名单文件。先停止对应界面/接收进程，再按清单恢复路径和权限，配置音频后启动；具体文件见备份说明。它不包含 R5 的完整 rootfs，不能把它当作 R5 回退到 R2 的整机固件。不要将这组旧程序覆盖到 R5 后仍称其为原版 R5。

当前整理没有改变正在运行的板端程序、没有重启或烧录。下一步整机验收必须以实际刷入 R5 后的结果单独记录。
