# M238 差异补丁

`feature/m238-drive-r9-lvds` 已包含 0001～0004 的累积结果。直接编译时用仓库根目录的 [README](../README.md) 和 [apply_overlay.sh](../scripts/apply_overlay.sh)。只有需要从历史分支重放改动或试验 60 fps 时才需要应用下列补丁。

这些文件是针对 **mCore-T113i_TinaSDK5 仓库根目录** 的 Git 二进制差异，使用 `git apply`。TinaSDK 工作副本由仓库的 overlay 脚本更新。补丁包含可执行位、字体和图片，推荐在 Linux 文件系统操作。

| 补丁 | 起点 → 终点 | 改动 |
| --- | --- | --- |
| [0001](0001-m238-dual-lvds-r6.patch) | `bf5d11a` → `dd75e65` | 512M Qt5 基线至 R6。双路 LVDS、面板与 PHY、NAND 分区、UART3、U-Boot 关闭显示、三色条 |
| [0002](0002-projection-receiver.patch) | `dd75e65` → `8f6d9f0` | 接收盒主机端、旧版 CarLife v1、H.264/PCM、电脑转发和测试 |
| [0003](0003-qt-drive-r8.patch) | `8f6d9f0` → `58ff406` | Qt 主页、界面素材、启动脚本、串口和 ADB 控制 |
| [0004](0004-projection-1080p30-r9.patch) | `58ff406` → `0c418a6` | 默认请求 1080p30，保留 720p30，修改界面、协商与回放 |
| [可选 0005](optional/0005-projection-1080p60.patch) | R9 → 试验版 | 增加接收程序和转发脚本的 60 fps 选项。保留 R9 默认值和界面，更新校验清单 |

## 校验与重放

在本分支根目录执行 `./scripts/verify_patches.sh`。它用临时 Git 索引逐步重放，检查 SHA-256、每一步的 Git 树和当前 R9 的 overlay、传输脚本、测试程序。不会修改当前工作区或暂存区。历史较浅时先执行 `git fetch origin feature/mcore-t113i-512m-qt5`。

要从 Qt5 基线重建 R9，在本分支根目录打开 Linux 终端，创建独立目标目录。下面会在目标目录暂存改动，不覆盖源分支。

```sh
set -eu
patches="$PWD/patches"
(cd "$patches" && sha256sum -c SHA256SUMS)
git clone --branch feature/mcore-t113i-512m-qt5 https://github.com/dshanpi/mCore-T113i_TinaSDK5.git ../m238-replay
cd ../m238-replay
git switch -c local/m238-r9 bf5d11a24b29222221d1467421c434b13264bd9d
while IFS= read -r file; do
    git apply --index --check "$patches/$file"
    git apply --index "$patches/$file"
done < "$patches/series"
test "$(git write-tree)" = c8b329c76fc7dba2d36bfa82d311cb785a94e6d4
```

如果当前目标已经是 R6 的 `dd75e65`，从 0002 开始，依次应用 0002、0003、0004。四个补丁复现 `0c418a6` 当时的目录树，历史文档也随提交还原。本分支另附补丁目录、校验脚本和换板说明。

## 可选 1080p60 试验

以下命令在干净的 R9 分支根目录执行，0005 不在默认 [series](series) 中。

```sh
git apply --check patches/optional/0005-projection-1080p60.patch
git apply patches/optional/0005-projection-1080p60.patch
board=overlay/buildroot/buildroot-201902/board/m238hvn03-lvds
g++ -std=c++11 -O2 -Wall -Wextra -Werror -DPROJECTION_CAPTURE "$board/projection.cpp" -o /tmp/m238-test
python3 -B scripts/test_projection.py /tmp/m238-test
```

随后按根目录 README 应用 overlay 并交叉编译。运行新版板端程序时用 `m238-projection --relay --60fps`、`m238-projection --usb --60fps` 或 `m238-projection --carlife 手机IPv4 --60fps`。单独启动前先退出已有接收会话。回放脚本可在 R9 的「等待电脑转发」状态下直接调用。

```sh
python3 scripts/projection_bridge.py --replay /path/to/1080p60.mp4 --fps 60 --start 12 --seconds 4
```

示例需要至少 16 秒、含音轨的 60 fps 视频。60 fps 试验不添加 Qt 菜单项。要撤销仓库中未提交的 0005，运行 `git apply -R patches/optional/0005-projection-1080p60.patch`。若已更新 SDK，需再次应用还原后的 overlay 并编译。

## 验证边界

正式版和可选补丁都已在隔离目录中执行 overlay 校验、ARM 交叉编译和模拟协议测试。R9 版接收端和 Qt 程序与 R9 交付镜像内的文件哈希相同，0005 接收程序与 60 fps 独立试验包的 ARM 程序哈希相同。R6 曾在实物上显示 Qt 并播放本地 1080p60 视频。R9 界面做过 QEMU ARM 离屏验证。60 fps 试验的 4 秒运动片段经模拟接收后，240 帧逐帧相同、PCM 768000 字节一致。手机、接收盒与硬件解码端到端帧率仍待实测。
