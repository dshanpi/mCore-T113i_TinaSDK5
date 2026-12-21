# 文档站维护

本网站沿用 [EinkOS 文档站](https://dshanpi.github.io/EinkOS/) 的 Astro 7.3.4＋Starlight 0.42.3。Markdown 正文和图片放在本仓库，构建后发布到 GitHub Pages。导航、搜索、深浅主题和页面目录由 Starlight 提供。

## 本地构建

需要 Node.js 22.12.0 或以上版本，推荐 Node.js 24。在仓库 `docs` 目录执行：

```sh
npm ci
npm run build
npm run preview -- --host 127.0.0.1
```

预览路径为 `/mCore-T113i_TinaSDK5/`。开发时使用 `npm run dev`；增加路由后重启开发服务。

## 文档组织

| 内容 | 维护位置 |
|---|---|
| 核心板、底板、模块、屏幕的独立规格与接口页 | `docs/hardware/`，每种硬件独立目录 |
| CarPlay、HMI、电子墨水屏等场景说明 | `docs/scenarios/`，每个场景独立目录 |
| 各系统的接线、安装、使用、开发、下载和验证教程 | `docs/systems/`，每个系统独立目录 |
| 站点入口与维护约定 | `docs/` 中对应入口及维护文档 |
| 完整工程说明 | `README.md` |
| 网站导航与页面路由 | `docs/routes.mjs` |
| 实板 framebuffer 截图 | `docs/public/images/` |
| 网站依赖与锁定版本 | `docs/package.json`、`docs/package-lock.json` |
| Pages 构建部署 | `.github/workflows/docs.yml` |

`docs/src/content/docs/`、`docs/dist/` 和复制的浏览器依赖是生成文件，不提交。正文继续使用相对 Markdown 链接，构建工具将已登记的正文转换为站点链接，将源码引用转换为 GitHub 链接。

全站顶层提供硬件、应用场景、系统入口。硬件按核心板、底板、模块、屏幕分类，硬件详情页关联适用场景与系统；场景页说明硬件组合和可进入的系统手册。系统内部侧栏只显示本系统的教程，历史资料也归入所属系统，不把不同系统的教程混排到一个通用目录。

增加页面时，先在对应分类下建立独立目录，再在 `routes.mjs` 登记源文件、站点路径、所属范围、标题及导航信息；字段及可选配置以该文件中的定义和同类页面为准。页面首行使用一级标题。需要在分类入口展示的内容同步登记入口信息，并检查从分类到详情、从详情到适用场景或系统的链接。

每个已发布系统至少维护概览、接线、烧录安装、使用、开发、下载、验证七类独立页面。`d320-carplay` 是 D320 直连触摸屏的独立调试手册，接线图使用 `data-hardware-explorer="d320"`，引用同一张底板实物并限定相关接口。同款屏幕的 `kvm-display` 手册使用 `data-hardware-explorer="kvm"`，让复位和 FEL 指向接收屏烧录说明。当前 `hdmi-carplay` 提供本仓库 HDMI CarPlay 手册，`lvds` 保存历史显示适配手册，`einkos` 提供外部文档入口及适配边界。未发布、未适配和历史状态必须可见，不能用分类卡片暗示不存在的镜像或 SDK 已可下载。历史资料保留真实版本和验收边界，不能用文档更新改变旧镜像事实。

## 自动构建与发布

当前文档分支为 `docs/platform-catalog`。推送该分支的文档、README 或工作流改动，会触发检查、构建和 GitHub Pages 部署；Pull Request 只构建，不部署。

首次部署需要在仓库 Settings → Pages 将 Source 设为 GitHub Actions，并允许 `github-pages` 环境从该文档分支部署。工作流的构建任务通过后，部署任务使用 Pages 权限上线。

也可使用工作流的手动入口指定 source_ref；只有包含该工作流的默认分支可在 GitHub 页面直接提供相应手动入口。部署地址：

[https://dshanpi.github.io/mCore-T113i_TinaSDK5/](https://dshanpi.github.io/mCore-T113i_TinaSDK5/)

部署成功以 Actions 结果与该网址的实际内容为准。将来更换文档分支，需要同步工作流、`sourceRef` 默认值和 Pages 环境分支限制。

## 检查

章节组织参考 [东山派 T113s4-SdNand 文档](https://dshanpi.100ask.net/docs/T113s4-SdNand/BoardIntroduction)：进入具体板卡或系统后，先说明硬件与资源，再按快速启动、功能使用、SDK 开发逐步展开。只借鉴文档组织，不复用该板的供电、连接器或镜像参数。本站继续使用 Astro＋Starlight，无需更换网站框架。

`routes.mjs` 的 `learningPaths` 指定手册内部的上一页/下一页。只对确实有顺序的教程启用，不从教程自动翻到历史记录或其他系统。已有系统的用户可直接进入启动检查，不强制先重刷。

实物交互图在 Markdown 中使用 `<div data-hardware-explorer="core"></div>` 或 `<div data-hardware-explorer="devkit"></div>`。`hardware-diagrams.mjs` 集中维护器件名称、说明、文档链接和相对原图的百分比矩形；构建时生成框选按钮与静态详情，`public/hardware-explorer.js` 处理点击、键盘和缩放。使用原始照片，不能裁切后仍沿用原坐标。图片说明用于定位器件，不把照片可见接口写成已完成实测。

核心板引脚查询使用 `<div data-core-pinout></div>`，板内 GPIO 表使用 `<div data-core-internal-pins></div>`。数据来自 `data/core-pinout.json`，原件保存在 `public/hardware/mcore-t113iw-pinout.xlsx` 和 `mcore-t113iw-core-v1.pdf`。更新原件后，在本目录执行 `python scripts/import-core-pinout.py`（需要 `openpyxl`），审查 JSON 差异，再运行 `npm run build`。构建按数据与渲染器内容更新缓存标识，不需要手工清空 Astro 缓存。普通站点构建使用已提交的 JSON，不依赖 Python。

源表空白保持为空；“未标注”不等于 NC，未给出电压时不得套用其他芯片参数。原理图与实物存在型号差异时在页面说明。发布前在浏览器检查四边筛选、GPIO/功能搜索、数字脚号精确搜索、组合筛选无结果、重置、脚号详情及 CSV 导出；对照原 XLSX 核验行数和关键字段。

`npm run build` 依次同步正文、测试链接转换、构建页面、检查生成页面的站内链接、锚点和静态资源。中文搜索索引随网站构建。外部 Release 附件需要按发布 Skill 单独检查，网站能构建不代表附件已经上传。

分类或导航修改后，检查三个顶层入口、各硬件和场景详情、每个系统的独立手册以及系统内侧栏。确认侧栏未混入其他系统，已发布系统的七类页面齐全，适配状态与下载入口一致。只改文档不需要重编译镜像或 SDK，也不需要操作实板。

再以真实读者走三条路线：只有硬件、已经装好系统、准备修改 SDK。每一步必须能定位工具、文件、执行终端、操作和预期结果。缺少配套排线资料、私有配置入口或历史打包组件时，应在路线入口说明停止条件。记录实际执行、静态核对与未执行的范围；不能把构建通过写成“全流程已验证”。本次示例见 [HDMI 教程流程核验](systems/hdmi-carplay/walkthrough-audit.md)。

Mermaid 图从本站加载运行库，渲染失败时保留源文本；没有实际终端录像时不添加空播放器。

## 发布系统版本

新增系统版本遵循 [文档与系统发布约定](PLATFORM.md) 和仓库 [发布 Skill](../skills/dshan-system-release/SKILL.md)。在同一个 Release 放镜像、对应 SDK 差异包、使用开发说明和校验文件，再更新该系统独立手册中的下载页与系统分类入口。不要只更新下载文件名而不核对镜像源码与 SDK 基线。

## 来源

框架参考 [EinkOS 的同仓库文档方案](https://github.com/dshanpi/EinkOS/blob/main/docs/SITE.md)，沿用其 Markdown 同步、链接转换和静态检查方式，改为本仓库的内容、路由与源码分支。Astro、Starlight、Mermaid 等依赖保留各自许可证。
