# 最小发布清单

`release.json` 是普通 JSON，放在该版本的公开附件中；Git 仓库保留一份相同副本。无需额外服务。

| 字段 | 要求 |
|---|---|
| `schema_version` | `1` |
| `repository` | `owner/repo` |
| `tag` | 本次 Release 的固定标签 |
| `channel` | `prerelease` 或 `stable` |
| `hardware` | 非空适用硬件说明 |
| `source_commit` | 镜像构建的 40 位 Git 提交 |
| `docs_url` | 该系统在 GitHub Pages 的手册地址，页面明确该版硬件与版本 |
| `image` | `file`、`sha256`、`bytes` |
| `sdk` | `file`、`sha256`、`bytes` |
| `instructions` | 公开使用及开发说明文件名 |
| `image_verification` | 对应镜像检查记录文件名 |
| `hardware_verification` | 实板记录文件名 |
| `base_sdk` | `name`、`version`、`acquisition`、`manifest`、`manifest_sha256`；`source_url` 可选 |
| `private_assets_included` | 必须为 `false` |
| `known_limitations` | 字符串数组，如实列出未测功能和开发缺口 |

SDK 压缩包中的 `SDK-PAIRING.json` 记录：`schema_version`、`release_tag`、`source_commit`、`image_sha256`、`base_sdk`。`base_sdk.manifest` 是 SDK 包内相对于包根目录的组件清单路径，`manifest_sha256` 固定其内容；包装目录允许有一层公共前缀。

本仓库差异包使用 `overlay/`、`meta/overlay.sha256`、`scripts/apply_overlay.sh` 和 `GETTING_STARTED.md`。门禁逐文件核验实际差异及说明/应用入口，拒绝仅有元数据的空 SDK。其他项目布局可在包内配套清单指定 `difference_root`、`difference_manifest`、`apply_script`、`build_instructions`；这些路径同样必须存在并通过校验。

`image_verification` 至少包含 `sha256`、`bytes`、`source_commit` 和 `identity_content_matches: 0`，并说明实际内容检查范围。`hardware_verification` 包含 `image_sha256`、`build_source_commit` 与实际测试状态。

`SHA256SUMS` 覆盖发布目录中除自身外的全部普通文件，包括清单、镜像、SDK 和说明。附件文件名使用相对路径，不跟随符号链接或越界路径。

稳定版还应在实板记录中提供 `stable_acceptance: true` 并无未解决的功能失败或待测项。这个声明必须有实测支撑，不能为了通过脚本而填写。预发布不要求假造全部实测通过。

## 文档归属与适用范围

Pages 将硬件、场景、系统作为独立分类；每个系统在 `docs/systems/<system>/` 维护自己的手册与版本记录。`docs_url` 应指向该系统手册，下载页再链接本清单对应的 Release。已发布系统至少具备概览、接线、烧录安装、使用、开发、下载、验证页面，且其侧栏只列出本系统内容。

硬件页与场景页可以关联多个系统，但每条关联都应说明实际适配状态。`hardware`、系统手册、下载页与验证记录必须使用一致的硬件适用范围；不能以某个场景或接口名称推定其他组合已支持。未发布系统、历史适配以及外部项目文档入口分别明确状态，无配套附件时不得展示为可下载系统。

历史说明与验证记录归入所属系统并保留原版本事实。分类调整、补写教程或更新文档提交不会改变镜像的构建提交和验证结论。

## 两种检查

```sh
# 仓库 / CI：只检查元数据结构，不意味着附件已通过。
python skills/dshan-system-release/scripts/check_release.py releases/<tag>.json

# 发布前：检查本地真实附件、全量校验、包内关联和敏感特征。
python skills/dshan-system-release/scripts/check_release.py releases/<tag>.json --assets /path/to/public-release
```

发布工具还要将远端附件列表与本地 `SHA256SUMS` 核对；支持 `digest: sha256:...` 时使用服务端摘要，否则下载核验。公开页面不能只检查上传 HTTP 状态。
