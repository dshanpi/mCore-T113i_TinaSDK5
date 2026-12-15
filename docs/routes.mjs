// Canonical Markdown stays in the repository; generated pages are ignored.
export const site = 'https://dshanpi.github.io';
export const base = '/mCore-T113i_TinaSDK5';
export const repository = 'https://github.com/dshanpi/mCore-T113i_TinaSDK5';
export const sourceRepository = process.env.DOCS_SOURCE_REPOSITORY || repository;
export const sourceRef = process.env.DOCS_SOURCE_REF || 'docs/platform-catalog';
export const routes = [
  { source: 'docs/OVERVIEW.md', slug: 'index', group: '开始使用', title: '产品与系统介绍' },
  { source: 'docs/HARDWARE.md', slug: 'hardware', group: '开始使用', title: '硬件规格' },
  { source: 'docs/INTERFACES.md', slug: 'interfaces', group: '开始使用', title: '接口与引脚' },
  { source: 'docs/INSTALL.md', slug: 'install', group: '开始使用', title: '安装与使用' },
  { source: 'docs/CATALOG.md', slug: 'downloads', group: '镜像与开发', title: '系统与 SDK 下载' },
  { source: 'docs/DEVELOPMENT.md', slug: 'development', group: '镜像与开发', title: '差异化 SDK 开发' },
  { source: 'docs/AI-WORKFLOW.md', slug: 'ai-workflow', group: '镜像与开发', title: 'AI 辅助开发' },
  { source: 'docs/demo-r6.md', slug: 'demo-r6', group: '当前 HDMI 工程', title: 'R6 版本与验证记录' },
  { source: 'README.md', slug: 'hdmi-project', group: '当前 HDMI 工程', title: '完整工程说明' },
  { source: 'docs/wireless.md', slug: 'wireless', group: '当前 HDMI 工程', title: '无线与音频开发记录' },
  { source: 'docs/PLATFORM.md', slug: 'release-guide', group: '维护文档与版本', title: '文档与系统发布约定' },
  { source: 'docs/SITE.md', slug: 'site', group: '维护文档与版本', title: '文档站维护' },
  { source: 'docs/delivery-r5.md', slug: 'history/delivery-r5', group: '历史版本与迁移资料', title: 'R5 交付与恢复记录' },
  { source: 'docs/test-firmware-r5.md', slug: 'history/test-firmware-r5', group: '历史版本与迁移资料', title: 'R5 测试固件记录' },
  { source: 'docs/lt9611-handoff.md', slug: 'history/lt9611-handoff', group: '历史版本与迁移资料', title: 'LVDS 转 HDMI 迁移记录' },
  { source: 'docs/drive.md', slug: 'history/drive', group: '历史版本与迁移资料', title: '旧 LVDS 车机界面' },
  { source: 'docs/projection.md', slug: 'history/projection', group: '历史版本与迁移资料', title: '旧投屏试验记录' },
  { source: 'docs/drive-wallpaper.md', slug: 'history/drive-wallpaper', group: '历史版本与迁移资料', title: '界面素材来源' }
];
export const sidebar = [...new Set(routes.map(page => page.group))].map(label => ({
  label,
  items: routes.filter(page => page.group === label).map(page => ({ label: page.title, slug: page.slug }))
}));
