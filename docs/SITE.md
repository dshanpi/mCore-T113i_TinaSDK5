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
| 使用介绍、规格、接口、安装、下载与开发教程 | `docs/*.md` |
| 完整工程说明 | `README.md` |
| 网站导航与页面路由 | `docs/routes.mjs` |
| 实板 framebuffer 截图 | `docs/public/images/` |
| 网站依赖与锁定版本 | `docs/package.json`、`docs/package-lock.json` |
| Pages 构建部署 | `.github/workflows/docs.yml` |

`docs/src/content/docs/`、`docs/dist/` 和复制的浏览器依赖是生成文件，不提交。正文继续使用相对 Markdown 链接，构建工具将已登记的正文转换为站点链接，将源码引用转换为 GitHub 链接。

增加页面时，在 `routes.mjs` 登记 source、slug、group、title。页面首行使用一级标题。历史资料保留真实版本和验收边界，不能用文档更新改变旧镜像事实。

## 自动构建与发布

当前文档分支为 `docs/platform-catalog`。推送该分支的文档、README 或工作流改动，会触发检查、构建和 GitHub Pages 部署；Pull Request 只构建，不部署。

首次部署需要在仓库 Settings → Pages 将 Source 设为 GitHub Actions，并允许 `github-pages` 环境从该文档分支部署。工作流的构建任务通过后，部署任务使用 Pages 权限上线。

也可使用工作流的手动入口指定 source_ref；只有包含该工作流的默认分支可在 GitHub 页面直接提供相应手动入口。部署地址：

[https://dshanpi.github.io/mCore-T113i_TinaSDK5/](https://dshanpi.github.io/mCore-T113i_TinaSDK5/)

部署成功以 Actions 结果与该网址的实际内容为准。将来更换文档分支，需要同步工作流、`sourceRef` 默认值和 Pages 环境分支限制。

## 检查

`npm run build` 依次同步正文、测试链接转换、构建页面、检查生成页面的站内链接、锚点和静态资源。中文搜索索引随网站构建。外部 Release 附件需要按发布 Skill 单独检查，网站能构建不代表附件已经上传。

Mermaid 图从本站加载运行库，渲染失败时保留源文本；没有实际终端录像时不添加空播放器。

## 发布系统版本

新增系统版本遵循 [文档与系统发布约定](PLATFORM.md) 和仓库 [发布 Skill](../skills/dshan-system-release/SKILL.md)。在同一个 Release 放镜像、对应 SDK 差异包、使用开发说明和校验文件，再更新 [系统下载页](CATALOG.md)。不要只更新下载文件名而不核对镜像源码与 SDK 基线。

## 来源

框架参考 [EinkOS 的同仓库文档方案](https://github.com/dshanpi/EinkOS/blob/main/docs/SITE.md)，沿用其 Markdown 同步、链接转换和静态检查方式，改为本仓库的内容、路由与源码分支。Astro、Starlight、Mermaid 等依赖保留各自许可证。
