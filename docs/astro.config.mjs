import { defineConfig } from 'astro/config';
import { unified } from '@astrojs/markdown-remark';
import starlight from '@astrojs/starlight';
import { remarkDocs } from './src/plugins/remark-docs.mjs';
import { syncContent, sourcePaths } from './scripts/prepare-docs.mjs';
import { site, base, repository, sidebar, legacyRoutes, hrefFor } from './routes.mjs';

export default defineConfig({
  site, base, trailingSlash: 'always',
  redirects: Object.fromEntries(Object.entries(legacyRoutes).map(([from, to]) => ['/' + from + '/', hrefFor(to)])),
  markdown: { processor: unified({ remarkPlugins: [remarkDocs] }) },
  integrations: [
    {
      name: 'mcore-canonical-docs',
      hooks: {
        'astro:server:setup': ({ server }) => {
          server.watcher.add(sourcePaths);
          const update = file => { if (sourcePaths.includes(file)) syncContent(); };
          server.watcher.on('change', update);
          server.watcher.on('add', update);
        }
      }
    },
    starlight({
      title: 'mCore-T113i 文档',
      description: 'mCore-T113i 硬件规格、接口接线、系统使用、镜像下载及同版本差异化 SDK 开发说明。',
      locales: { root: { label: '简体中文', lang: 'zh-CN' } },
      social: [{ icon: 'github', label: 'GitHub', href: repository }],
      sidebar,
      components: { Sidebar: './src/components/Sidebar.astro', PageTitle: './src/components/PageTitle.astro' },
      customCss: ['./src/styles/custom.css', './src/styles/core-pinout.css'],
      head: [{ tag: 'script', attrs: { type: 'module', src: base + '/enhance.js?v=3' } }]
    })
  ]
});
