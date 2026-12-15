# 使用 HDMI / CarPlay 演示

适用版本为 R6-DEMO。请先完成 [启动与功能检查](quickstart.md)。本页面向已在本地配置自己设备身份的板子；公开镜像不带身份，不能直接完成完整 CarPlay。本版真实手机画面、音频及长时间运行仍待现场验收，当前已通过的项目见 [R6 验证记录](../../demo-r6.md)。

## 1. 检查开机页面

上电后应进入 HDMI 上的 Qt CarPlay 连接页。R6 自动准备无线接口，启动 5 GHz 热点，并开放 5 分钟蓝牙发现窗口，无需手动执行普通开发版的热点启动流程。

串口可检查状态：

```sh
t113-test status
lt9611ctl status
```

连接页面、热点就绪和手机媒体会话是不同状态。界面就绪不等于手机已经通过认证，也不等于已经收到视频。

## 2. 确认本地设备身份

公开镜像不含设备证书、私钥和手机配对数据。全新板在没有自己的设备身份时，只能进行界面、热点和蓝牙发现等检查，无法建立完整 CarPlay。

接收端读取以下两个固定文件。只使用自己设备的配套材料，不能把任意证书或 PEM 文件改名后放进去。

| 板端路径 | 接收端要求 |
|---|---|
| `/etc/t113-mfi/identity.pk8` | 未加密的 PKCS#8 DER、EC P-256 私钥 |
| `/etc/t113-mfi/certificate.p7b` | 与私钥配套的 PKCS#7 DER 配件证书 |
| `/etc/t113-pairing/` | 接收端的配对状态目录；不是证书存放位置 |

**当前没有经过新板验收的公开身份传输教程。** R6 演示板采用本地独立备份恢复；维护 ADB 有断连问题，不能作为新用户必然可用的导入路径。没有已配置身份或已确认的本地维护通道时，本页到此停止，继续完成 [公开镜像启动检查](quickstart.md) 即可。

以下仅是首次配置的板端安装步骤，前提是维护者已经通过自己的私有通道，把两个文件放到了板端 `/mnt/UDISK/private-identity/`。它不包含电脑到板子的传输步骤，未在本轮重新导入实板验证。若当前有手机会话，先结束会话。**已有身份的板不执行首次安装**；下面也会检查目标文件，拒绝覆盖。需要恢复或更换身份时，先另做本地备份与恢复核验。

```sh
# 板端 Shell；仅针对已有的私有暂存文件，不从网络获取身份。
SRC=/mnt/UDISK/private-identity
if [ -e /etc/t113-mfi/identity.pk8 ] || [ -e /etc/t113-mfi/certificate.p7b ]; then
    echo 'Existing identity found; nothing replaced.'
elif [ -s "$SRC/identity.pk8" ] && [ -s "$SRC/certificate.p7b" ]; then
    (
        set -e
        umask 077
        mkdir -p /etc/t113-mfi
        chmod 700 /etc/t113-mfi
        cp "$SRC/identity.pk8" /etc/t113-mfi/identity.pk8
        cp "$SRC/certificate.p7b" /etc/t113-mfi/certificate.p7b
        chmod 600 /etc/t113-mfi/identity.pk8 /etc/t113-mfi/certificate.p7b
        sync
        echo 'Identity files installed; authentication still needs testing.'
    )
else
    echo 'Missing local identity files; nothing copied.'
fi
```

只在看到 `Identity files installed` 且没有错误时继续；若复制中途失败，可能只写入了其中一个文件，应先核查并按本地备份流程恢复，不反复覆盖。目录权限为 `0700`、文件为 `0600`。执行 `t113-test status`，出现 `Product identity files: present (authentication not implied)` 仅表示两个文件可读，不验证私钥、证书是否配套或认证是否通过。接收端实际认证成功并建立媒体会话才算下一阶段成功。

本地安装完成后可执行 `sync`、`reboot`，等待重新进入连接页再发起配对；这是软件重启，不是独立断电测试。私有暂存文件也按私有备份管理，不随 UDISK、运行板 rootfs 或日志打包公开。公开包不提供真实身份样例，恢复过身份的运行板不能直接导出为公开镜像。

## 3. 在 iPhone 发起连接

1. 手机开启 Wi-Fi、蓝牙和 Siri，首次连接时保持解锁。
2. 进入「设置 → 通用 → CarPlay 车载」，选择 **T113i-Drive**。
3. 核对 HDMI 和手机显示的六位配对码，在两端确认。板端可用本地键盘、鼠标或串口命令 `m238-control ok`。
4. 手机提示使用 CarPlay 时允许，等待蓝牙完成无线网络交接和媒体连接。

正常流程不需要扫码、手动加入热点或连接 USB 投屏。仅连接热点不会自动触发 CarPlay。

发现窗口超时后，点击页面的“重新开启蓝牙发现”，或在串口执行：

```sh
m238-control carplay
```

R6 的重新发现操作只改变发现状态，不重启正在工作的媒体接收端。出现配对码时先完成确认；配对确认窗口为 120 秒。

## 4. 没有触摸屏时操作

键盘左右键、回车和 Esc，以及 USB 鼠标，用于 **Qt 本地界面**。串口命令按当前需要单独选一条执行，不能三条一起运行：

| 命令 | 用途 |
|---|---|
| `m238-control carplay` | 进入连接页或重新开放发现 |
| `m238-control ok` | 核对当前配对码后确认 |
| `m238-control home` | 退出连接页，回到本地首页 |

`home` 返回本地首页，可能结束由界面启动的当前连接，不要在演示播放中随意执行。

实体鼠标到手机 CarPlay 画布的映射尚未完成。开发调试可在接收端已经运行、输入 FIFO 已建立时，使用 1920×1080 坐标模拟一次点击；必须发送按下和松开两步：

```sh
if [ -p /run/t113-wireless/input ]; then
    t113-timeout 2 sh -c \
        'printf "960 540 1\n960 540 0\n" > /run/t113-wireless/input'
else
    echo 'CarPlay input is not ready.'
fi
```

坐标中心只是操作示例，应按实际画面选择位置。`t113-timeout` 是镜像内的工具，超时退出码为 `124`，表示接收端没有及时读取；不要移除超时后反复写入。只有 FIFO 文件存在并不能证明接收端还在运行。历史增量系统已验证模拟点击与滑动，R6 仍需随真实手机会话复测。

## 5. 音频与排查

本版音频走 TEST PLUS 的 J4/J5 功放喇叭，HDMI 不提供音频。先按 [喇叭接线](wiring.md#3-接喇叭和本地输入设备) 检查独立正负端，再判断软件状态。麦克风、Siri 音频、音乐与提示音多流混音尚未验收。

| 现象 | 先检查什么 |
|---|---|
| HDMI 无画面 | 显示器输入、模块供电、DSI 排线方向，执行 `lt9611ctl status` |
| 手机找不到 T113i-Drive | 手机 Wi-Fi / 蓝牙开关；重新执行 `m238-control carplay` 开启发现 |
| 出现配对码但没有继续 | 核对两端数字并在 120 秒内分别确认 |
| 配对完成但认证失败 | 是否在本地独立配置了该设备可用的身份；不要将身份文件贴入公开问题 |
| 本地鼠标能点击，手机画面不能点 | 当前仅支持本地 Qt 输入，手机画布需另外接入触摸事件 |
| ADB 连接后断开 | 当前维护 ADB 存在已知问题，改用串口维护 |

进一步修改与定位见 [配套 SDK 开发](development.md)。历史协议与音频实现细节保留在 [无线开发记录](../../wireless.md)，其中旧版本的成功记录不代替 R6 验收。
