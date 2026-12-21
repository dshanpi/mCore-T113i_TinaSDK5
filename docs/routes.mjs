// Canonical Markdown, with independent hardware, scenario and system manuals.
export const site = 'https://dshanpi.github.io';
export const base = '/mCore-T113i_TinaSDK5';
export const repository = 'https://github.com/dshanpi/mCore-T113i_TinaSDK5';
export const sourceRepository = process.env.DOCS_SOURCE_REPOSITORY || repository;
export const sourceRef = process.env.DOCS_SOURCE_REF || 'docs/platform-catalog';
export const routes = [
  {"source":"docs/OVERVIEW.md","slug":"index","scope":"home","title":"mCore-T113i 使用文档","navTitle":"文档首页","group":"目录","catalog":true},
  {"source":"docs/hardware/index.md","slug":"hardware","scope":"hardware","title":"硬件资料","navTitle":"全部硬件","group":"目录","catalog":true,"aliases":["docs/HARDWARE.md","docs/INTERFACES.md"]},
  {"source":"docs/hardware/mcore-t113i.md","slug":"hardware/mcore-t113i","scope":"hardware","title":"mCore-T113i 核心板","navTitle":"mCore-T113i 核心板","group":"核心板"},
  {"source":"docs/hardware/mcore-t113i/pinout.md","slug":"hardware/mcore-t113i/pinout","scope":"hardware","title":"mCore-T113iW 140P 引脚与复用","navTitle":"140P 引脚与复用查询","group":"核心板"},
  {"source":"docs/hardware/test-plus-v11.md","slug":"hardware/test-plus-v11","scope":"hardware","title":"TEST PLUS V1.1 底板","navTitle":"TEST PLUS V1.1","group":"底板"},
  {"source":"docs/hardware/lvds-board.md","slug":"hardware/lvds-board","scope":"hardware","title":"M238 专用 LVDS 底板","navTitle":"M238 专用 LVDS 底板","group":"底板"},
  {"source":"docs/hardware/d320fpc2403.md","slug":"hardware/d320fpc2403","scope":"hardware","title":"D320 3.2 英寸 MIPI DSI 触摸屏","navTitle":"D320 触摸屏","group":"显示模块与屏幕"},
  {"source":"docs/hardware/lt9611.md","slug":"hardware/lt9611","scope":"hardware","title":"LT9611 HDMI 模块","navTitle":"LT9611 HDMI 模块","group":"显示模块与屏幕"},
  {"source":"docs/hardware/m238hvn03.md","slug":"hardware/m238hvn03","scope":"hardware","title":"M238HVN03 23.8 寸屏幕","navTitle":"M238HVN03 屏幕","group":"显示模块与屏幕"},
  {"source":"docs/hardware/resources.md","slug":"hardware/resources","scope":"hardware","title":"原理图与硬件资料下载","navTitle":"原理图与资料下载","group":"资料下载"},
  {"source":"docs/scenarios/index.md","slug":"scenarios","scope":"scenarios","title":"按应用场景选教程","navTitle":"全部场景","group":"目录","catalog":true},
  {"source":"docs/scenarios/carplay.md","slug":"scenarios/carplay","scope":"scenarios","title":"CarPlay 车载娱乐","navTitle":"CarPlay 车载娱乐","group":"应用场景"},
  {"source":"docs/scenarios/kvm-display/index.md","slug":"scenarios/kvm-display","scope":"scenarios","title":"无线 HDMI 接收屏","navTitle":"无线 HDMI 接收屏","group":"应用场景"},
  {"source":"docs/scenarios/hmi.md","slug":"scenarios/hmi","scope":"scenarios","title":"工业 HMI 与 LVDS 显示","navTitle":"工业 HMI","group":"应用场景"},
  {"source":"docs/scenarios/eink.md","slug":"scenarios/eink","scope":"scenarios","title":"墨水屏信息看板","navTitle":"墨水屏信息看板","group":"应用场景"},
  {"source":"docs/systems/index.md","slug":"systems","scope":"systems","title":"系统手册","navTitle":"全部系统","group":"目录","catalog":true,"aliases":["docs/CATALOG.md"]},
  {"source":"docs/systems/hdmi-carplay/index.md","slug":"systems/hdmi-carplay","scope":"hdmi","title":"HDMI CarPlay 系统","navTitle":"系统介绍与阅读路线","group":"开始之前"},
  {"source":"docs/systems/hdmi-carplay/wiring.md","slug":"systems/hdmi-carplay/wiring","scope":"hdmi","title":"HDMI CarPlay：硬件接线","navTitle":"1. 接口与接线","group":"快速启动使用"},
  {"source":"docs/systems/hdmi-carplay/downloads.md","slug":"systems/hdmi-carplay/downloads","scope":"hdmi","title":"HDMI CarPlay：镜像与配套 SDK","navTitle":"2. 下载镜像与资料","group":"快速启动使用"},
  {"source":"docs/systems/hdmi-carplay/install.md","slug":"systems/hdmi-carplay/install","scope":"hdmi","title":"HDMI CarPlay：烧录与首次启动","navTitle":"3. 烧录系统","group":"快速启动使用","aliases":["docs/INSTALL.md"]},
  {"source":"docs/systems/hdmi-carplay/quickstart.md","slug":"systems/hdmi-carplay/quickstart","scope":"hdmi","title":"HDMI CarPlay：启动与功能检查","navTitle":"4. 启动与功能检查","group":"快速启动使用"},
  {"source":"docs/systems/hdmi-carplay/use.md","slug":"systems/hdmi-carplay/use","scope":"hdmi","title":"HDMI CarPlay：连接与使用","navTitle":"iPhone 连接（已有身份）","group":"CarPlay 使用"},
  {"source":"docs/systems/hdmi-carplay/development.md","slug":"systems/hdmi-carplay/development","scope":"hdmi","title":"HDMI CarPlay：SDK 开发","navTitle":"准备 SDK 与编译差异源码","group":"Tina5 SDK 开发","aliases":["docs/DEVELOPMENT.md"]},
  {"source":"docs/demo-r6.md","slug":"systems/hdmi-carplay/validation","scope":"hdmi","title":"HDMI CarPlay：R6 验证记录","navTitle":"R6 实板验证记录","group":"版本与验证"},
  {"source":"docs/systems/hdmi-carplay/walkthrough-audit.md","slug":"systems/hdmi-carplay/walkthrough-audit","scope":"hdmi","title":"HDMI CarPlay：教程流程核验","navTitle":"教程已核验与待补项","group":"版本与验证"},
  {"source":"docs/wireless.md","slug":"systems/hdmi-carplay/technical/wireless","scope":"hdmi","title":"HDMI CarPlay：无线与音频开发记录","navTitle":"无线与音频","group":"技术与历史记录"},
  {"source":"README.md","slug":"systems/hdmi-carplay/technical/project","scope":"hdmi","title":"HDMI CarPlay：完整工程记录","navTitle":"完整工程记录","group":"技术与历史记录"},
  {"source":"docs/delivery-r5.md","slug":"systems/hdmi-carplay/history/delivery-r5","scope":"hdmi","title":"HDMI CarPlay：R5 交付记录","navTitle":"R5 交付记录","group":"技术与历史记录"},
  {"source":"docs/test-firmware-r5.md","slug":"systems/hdmi-carplay/history/test-firmware-r5","scope":"hdmi","title":"HDMI CarPlay：R5 固件记录","navTitle":"R5 固件记录","group":"技术与历史记录"},
  {"source":"docs/lt9611-handoff.md","slug":"systems/hdmi-carplay/history/lt9611-handoff","scope":"hdmi","title":"HDMI CarPlay：LVDS 转 HDMI 迁移记录","navTitle":"迁移记录","group":"技术与历史记录"},
  {"source":"docs/systems/d320-carplay/index.md","slug":"systems/d320-carplay","scope":"d320","title":"D320 触摸屏 CarPlay 系统","navTitle":"系统介绍与阅读路线","group":"开始之前"},
  {"source":"docs/systems/d320-carplay/wiring.md","slug":"systems/d320-carplay/wiring","scope":"d320","title":"D320 接线与排线方向","navTitle":"1. 连接屏幕与底板","group":"快速启动"},
  {"source":"docs/systems/d320-carplay/downloads.md","slug":"systems/d320-carplay/downloads","scope":"d320","title":"D320 R4 文件与校验","navTitle":"2. 获取文件与校验","group":"快速启动"},
  {"source":"docs/systems/d320-carplay/install.md","slug":"systems/d320-carplay/install","scope":"d320","title":"烧录 D320 R4 到 SPI NAND","navTitle":"3. 进入 FEL 并烧录","group":"快速启动"},
  {"source":"docs/systems/d320-carplay/quickstart.md","slug":"systems/d320-carplay/quickstart","scope":"d320","title":"D320 开机与板端自检","navTitle":"4. 开机与板端自检","group":"快速启动"},
  {"source":"docs/systems/d320-carplay/use.md","slug":"systems/d320-carplay/use","scope":"d320","title":"D320 触控与无线 CarPlay","navTitle":"使用触屏和连接 iPhone","group":"使用与排查"},
  {"source":"docs/systems/d320-carplay/troubleshooting.md","slug":"systems/d320-carplay/troubleshooting","scope":"d320","title":"D320 故障排查","navTitle":"灰屏、竖纹与重连","group":"使用与排查"},
  {"source":"docs/systems/d320-carplay/development.md","slug":"systems/d320-carplay/development","scope":"d320","title":"D320 差异 SDK 开发","navTitle":"核对底包与修改源码","group":"Tina5 SDK 开发"},
  {"source":"docs/systems/d320-carplay/build.md","slug":"systems/d320-carplay/build","scope":"d320","title":"D320 编译与打包","navTitle":"编译应用、内核与镜像","group":"Tina5 SDK 开发"},
  {"source":"docs/systems/d320-carplay/validation.md","slug":"systems/d320-carplay/validation","scope":"d320","title":"D320 R4 实板验证记录","navTitle":"实测结果与待测项","group":"版本与验证"},
  {"source":"docs/systems/kvm-display/index.md","slug":"systems/kvm-display","scope":"kvm","title":"KVM Display 无线接收屏","navTitle":"系统介绍与阅读路线","group":"开始之前"},
  {"source":"docs/systems/kvm-display/first-run.md","slug":"systems/kvm-display/first-run","scope":"kvm","title":"KVM Display R2 上手教程 · 从接线到第一帧","navTitle":"上手教程 · 从接线到第一帧","group":"开始之前"},
  {"source":"docs/systems/kvm-display/wiring.md","slug":"systems/kvm-display/wiring","scope":"kvm","title":"连接 D320、底板喇叭与 A133","navTitle":"1. 双板接线","group":"快速启动"},
  {"source":"docs/systems/kvm-display/downloads.md","slug":"systems/kvm-display/downloads","scope":"kvm","title":"KVM Display R2 镜像、应用与 SDK","navTitle":"2. 下载与校验","group":"快速启动"},
  {"source":"docs/systems/kvm-display/install.md","slug":"systems/kvm-display/install","scope":"kvm","title":"把 KVM Display R2 写入 SPI NAND","navTitle":"3. 烧录与首次启动","group":"快速启动"},
  {"source":"docs/systems/kvm-display/quickstart.md","slug":"systems/kvm-display/quickstart","scope":"kvm","title":"KVM Display 本地自检","navTitle":"4. 检查显示与声音","group":"快速启动"},
  {"source":"docs/systems/kvm-display/use.md","slug":"systems/kvm-display/use","scope":"kvm","title":"配对与接收 A133 音视频","navTitle":"5. 双板配对与图传","group":"使用与排查"},
  {"source":"docs/systems/kvm-display/development.md","slug":"systems/kvm-display/development","scope":"kvm","title":"KVM Display R2 开发与重建","navTitle":"差异 SDK 与应用源码","group":"Tina5 SDK 开发"},
  {"source":"docs/systems/kvm-display/validation.md","slug":"systems/kvm-display/validation","scope":"kvm","title":"KVM Display R2 验证与已知限制","navTitle":"实测数据与待测项","group":"版本与验证"},
  {"source":"docs/systems/lvds/index.md","slug":"systems/lvds","scope":"lvds","title":"M238 LVDS 显示系统","navTitle":"系统介绍","group":"显示适配"},
  {"source":"docs/systems/lvds/wiring.md","slug":"systems/lvds/wiring","scope":"lvds","title":"M238 LVDS：硬件接线","navTitle":"硬件接线","group":"显示适配"},
  {"source":"docs/systems/lvds/development.md","slug":"systems/lvds/development","scope":"lvds","title":"M238 LVDS：显示与 SDK 开发","navTitle":"显示与 SDK 开发","group":"显示适配"},
  {"source":"docs/systems/lvds/downloads.md","slug":"systems/lvds/downloads","scope":"lvds","title":"M238 LVDS：版本与源码","navTitle":"版本与源码","group":"显示适配"},
  {"source":"docs/drive.md","slug":"systems/lvds/history/drive","scope":"lvds","title":"M238 LVDS：历史车机界面","navTitle":"历史车机界面","group":"技术与历史记录"},
  {"source":"docs/projection.md","slug":"systems/lvds/history/projection","scope":"lvds","title":"M238 LVDS：历史投屏试验","navTitle":"历史投屏试验","group":"技术与历史记录"},
  {"source":"docs/drive-wallpaper.md","slug":"systems/lvds/history/drive-wallpaper","scope":"lvds","title":"M238 LVDS：界面素材来源","navTitle":"界面素材来源","group":"技术与历史记录"},
  {"source":"docs/systems/einkos/index.md","slug":"systems/einkos","scope":"einkos","title":"EinkOS 墨水屏系统","navTitle":"系统与官方教程","group":"系统手册"},
  {"source":"docs/AI-WORKFLOW.md","slug":"guides/ai-development","scope":"guides","title":"AI 与 LYNX 辅助开发","navTitle":"AI 与 LYNX","group":"开发工具"},
  {"source":"docs/PLATFORM.md","slug":"maintain/releases","scope":"maintain","title":"文档与系统发布约定","navTitle":"系统发布约定","group":"维护"},
  {"source":"docs/SITE.md","slug":"maintain/site","scope":"maintain","title":"文档站维护","navTitle":"文档站维护","group":"维护"}
];
export const categories = [
  {
    "label": "文档首页",
    "slug": "index",
    "scopes": [
      "home"
    ]
  },
  {
    "label": "硬件资料",
    "slug": "hardware",
    "scopes": [
      "hardware"
    ]
  },
  {
    "label": "应用场景",
    "slug": "scenarios",
    "scopes": [
      "scenarios"
    ]
  },
  {
    "label": "系统手册",
    "slug": "systems",
    "scopes": [
      "systems",
      "hdmi",
      "d320",
      "kvm",
      "lvds",
      "einkos"
    ]
  }
];
export const contexts = {
  "home": {
    "title": "文档导航",
    "description": "选择硬件、场景或系统",
    "back": null
  },
  "hardware": {
    "title": "硬件资料",
    "description": "核心板、底板、模块与屏幕",
    "back": "index"
  },
  "scenarios": {
    "title": "应用场景",
    "description": "先选用途，再看硬件与系统",
    "back": "index"
  },
  "systems": {
    "title": "系统手册",
    "description": "每套系统有自己的教程",
    "back": "index"
  },
  "hdmi": {
    "title": "HDMI CarPlay",
    "description": "TEST PLUS V1.1 ＋ LT9611",
    "back": "systems"
  },
  "d320": {
    "title": "D320 触摸屏 CarPlay",
    "description": "TEST PLUS V1.1 ＋ 3.2 英寸 DSI",
    "back": "systems"
  },
  "kvm": {
    "title": "KVM Display",
    "description": "A133 DsKVM 发送 ＋ D320 接收",
    "back": "systems"
  },
  "lvds": {
    "title": "M238 LVDS 显示",
    "description": "专用 LVDS 底板 ＋ M238HVN03",
    "back": "systems"
  },
  "einkos": {
    "title": "EinkOS",
    "description": "墨水屏系统与官方教程",
    "back": "systems"
  },
  "guides": {
    "title": "开发工具",
    "description": "AI 与 LYNX 辅助开发",
    "back": "index"
  },
  "maintain": {
    "title": "文档维护",
    "description": "给文档和镜像维护者",
    "back": "index"
  }
};
export const hrefFor = slug => base + '/' + (slug === 'index' ? '' : slug + '/');
// Explicit learning order: pagination must never enter another system or history.
export const learningPaths = [
  ['systems/hdmi-carplay', 'systems/hdmi-carplay/wiring', 'systems/hdmi-carplay/downloads',
    'systems/hdmi-carplay/install', 'systems/hdmi-carplay/quickstart', 'systems/hdmi-carplay/use',
    'systems/hdmi-carplay/development'],
  routes.filter(page => page.scope === 'd320').map(page => page.slug),
  routes.filter(page => page.scope === 'kvm').map(page => page.slug),
  ['systems/lvds', 'systems/lvds/downloads', 'systems/lvds/wiring', 'systems/lvds/development'],
];
export function adjacentPages(slug) {
  const sequence = learningPaths.find(path => path.includes(slug));
  if (!sequence) return { prev: false, next: false };
  const index = sequence.indexOf(slug);
  const link = target => {
    const page = routes.find(route => route.slug === target);
    return page ? { label: page.navTitle, link: hrefFor(page.slug) } : false;
  };
  return { prev: link(sequence[index - 1]), next: link(sequence[index + 1]) };
}
export const routeForPath = pathname => {
  const slug = decodeURI(pathname).replace(new RegExp('^' + base + '/?'), '').replace(/\/$/, '') || 'index';
  return routes.find(route => route.slug === slug);
};
export function navigationFor(scope) {
  if (scope === 'home') return categories.map(item => ({ ...item, title: item.label, navTitle: item.label, group: '分类入口' }));
  if (scope === 'systems') return routes
    .filter(item => ['systems', 'systems/hdmi-carplay', 'systems/d320-carplay', 'systems/kvm-display', 'systems/lvds', 'systems/einkos'].includes(item.slug))
    .map(item => ({ ...item, navTitle: item.scope === 'systems' ? '全部系统' : item.title, group: item.scope === 'systems' ? '目录' : '系统列表' }));
  return routes.filter(item => item.scope === scope);
}
export const sidebar = Object.entries(contexts).map(([scope, context]) => ({
  label: context.title, collapsed: true,
  items: routes.filter(page => page.scope === scope).map(page => ({ label: page.navTitle, slug: page.slug }))
}));
export const legacyRoutes = {
  "interfaces": "hardware",
  "install": "systems/hdmi-carplay/install",
  "downloads": "systems",
  "development": "systems/hdmi-carplay/development",
  "ai-workflow": "guides/ai-development",
  "demo-r6": "systems/hdmi-carplay/validation",
  "hdmi-project": "systems/hdmi-carplay/technical/project",
  "wireless": "systems/hdmi-carplay/technical/wireless",
  "release-guide": "maintain/releases",
  "site": "maintain/site",
  "history/delivery-r5": "systems/hdmi-carplay/history/delivery-r5",
  "history/test-firmware-r5": "systems/hdmi-carplay/history/test-firmware-r5",
  "history/lt9611-handoff": "systems/hdmi-carplay/history/lt9611-handoff",
  "history/drive": "systems/lvds/history/drive",
  "history/projection": "systems/lvds/history/projection",
  "history/drive-wallpaper": "systems/lvds/history/drive-wallpaper"
};
