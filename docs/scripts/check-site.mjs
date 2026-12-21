import { readFileSync, readdirSync, existsSync, statSync } from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { base, routes, adjacentPages, hrefFor, navigationFor, repository } from '../routes.mjs';

const dist = fileURLToPath(new URL('../dist/', import.meta.url));
const walk = dir => readdirSync(dir, { withFileTypes: true }).flatMap(entry => {
  const file = path.join(dir, entry.name);
  return entry.isDirectory() ? walk(file) : [file];
});
const html = new Map(walk(dist).filter(file => file.endsWith('.html')).map(file => [file, readFileSync(file, 'utf8')]));
const failures = [];
for (const page of routes) {
  const file = path.join(dist, page.slug === 'index' ? '' : page.slug, 'index.html');
  if (!existsSync(file)) failures.push('Missing route: ' + page.slug);
}
for (const asset of ['enhance.js', 'vendor/mermaid.min.js']) {
  if (!existsSync(path.join(dist, asset))) failures.push('Missing local runtime: ' + asset);
}
for (const [file, text] of html) {
  const relative = path.relative(dist, file).replaceAll('\\', '/').replace(/index\.html$/, '');
  const current = new URL(base + '/' + relative, 'https://docs.invalid');
  for (const match of text.matchAll(/\b(?:href|src|data-src)=["']([^"']+)["']/g)) {
    const value = match[1].replaceAll('&amp;', '&');
    let url;
    try { url = new URL(value, current); } catch { failures.push('Invalid URL: ' + value); continue; }
    if (url.origin !== current.origin) continue;
    if (url.pathname !== base && !url.pathname.startsWith(base + '/')) {
      failures.push(relative + ': missing base prefix: ' + value); continue;
    }
    let target;
    try { target = path.resolve(dist, '.' + decodeURIComponent(url.pathname.slice(base.length))); }
    catch { failures.push(relative + ': invalid encoding: ' + value); continue; }
    if (path.relative(dist, target).startsWith('..')) { failures.push('Path escapes built site'); continue; }
    if (existsSync(target) && statSync(target).isDirectory()) target = path.join(target, 'index.html');
    if (!existsSync(target)) { failures.push(relative + ': missing target: ' + value); continue; }
    if (url.hash && html.has(target)) {
      let id;
      try { id = decodeURIComponent(url.hash.slice(1)); } catch { failures.push('Invalid anchor encoding'); continue; }
      const ids = [...html.get(target).matchAll(/\bid=["']([^"']+)["']/g)].map(item => item[1]);
      if (!ids.includes(id)) failures.push(relative + ': missing anchor: ' + value);
    }
  }
}
// Inspect rendered Markdown only: an automatic sidebar or footer link must
// not hide a missing path from a hardware, scenario or system landing page.
const d320 = 'systems/d320-carplay';
const kvm = 'systems/kvm-display';
const firstRun = kvm + '/first-run';
const rendered = slug => html.get(path.join(dist, slug === 'index' ? '' : slug, 'index.html')) || '';
const body = slug => rendered(slug).split('sl-markdown-content')[1]?.split('<footer')[0] || '';
const links = markup => [...markup.matchAll(/<a\b[^>]*\bhref="([^"]+)"/g)].map(m => m[1].split('#')[0]);
for (const [entry, target] of [
  ['index', firstRun], ['systems', firstRun], ['scenarios/kvm-display', firstRun],
  [kvm, firstRun], [kvm + '/downloads', firstRun], [kvm + '/use', firstRun],
  ...['wiring', 'downloads', 'install', 'quickstart', 'use', 'development', 'validation']
    .map(page => [firstRun, kvm + '/' + page]),
  ['index', kvm], ['systems', kvm], ['scenarios', 'scenarios/kvm-display'], ['scenarios/kvm-display', kvm],
  ['hardware', kvm], ['hardware/mcore-t113i', kvm], ['hardware/test-plus-v11', kvm], ['hardware/d320fpc2403', kvm],
  ['index', d320], ['systems', d320], ['scenarios/carplay', d320],
  ['hardware', 'hardware/d320fpc2403'], ['hardware/d320fpc2403', d320]
]) {
  const hrefs = links(body(entry));
  if (!hrefs.includes(hrefFor(target)) &&
      !(entry === 'hardware/d320fpc2403' && hrefs.includes(hrefFor(d320 + '/wiring')))) {
    failures.push(entry + ': missing manual entry for ' + target);
  }
}

// R4 is a local build. Revisit this guard when paired assets are published.
for (const slug of [d320, d320 + '/downloads']) {
  const content = body(slug);
  const text = content.replace(/<[^>]*>/g, '');
  if (!/R4/i.test(text) || !/本地|未.{0,8}(发布|公开|上架|提供下载)|暂不.{0,6}(下载|发布|公开)/.test(text)) {
    failures.push(slug + ': show R4 availability in the article');
  }
  for (const href of links(content)) {
    if (href.startsWith(repository + '/releases/download/') || href.startsWith(repository + '/releases/tag/')) {
      failures.push(slug + ': unexpected release link for local R4: ' + href);
    }
  }
}
// R2 is a separate system, with three paired assets and dedicated FEL instructions.
const tag = 'kvm-display-r2-20261221';
const downloads = links(body(kvm + '/downloads'));
for (const url of [
  repository + '/releases/tag/' + tag,
  ...['T113i_D320_KVM_Display_R2.img', 'DsKVM_Direct80_R2_Apps.tar.gz',
    'T113i_D320_KVM_Display_R2_SDK.tar.gz', 'SHA256SUMS', 'release.json']
    .map(name => repository + '/releases/download/' + tag + '/' + name)
]) {
  if (!downloads.includes(url)) failures.push('Missing KVM Display asset link: ' + url);
}
if (!body(kvm + '/wiring').includes('data-hardware-explorer-root="kvm"')) {
  failures.push('Missing KVM Display hardware locator');
}
for (const slug of [firstRun, kvm + '/use']) {
  if (!body(slug).includes(base + '/images/kvm-osd-r2.png')) failures.push(slug + ': missing KVM status bar preview');
}
for (const scope of ['d320', 'kvm']) {
  const manual = navigationFor(scope);
  for (const { slug } of manual) {
    const page = rendered(slug);
    const nav = page.match(new RegExp('<nav\\b[^>]*data-doc-scope="' + scope + '"[^>]*>[\\s\\S]*?</nav>'))?.[0] || '';
    if (scope === 'kvm' && links(body(slug)).some(href =>
      href.startsWith(hrefFor('systems')) && !href.startsWith(hrefFor(kvm)))) {
      failures.push(slug + ': unexpected link to a different system in KVM Display instructions');
    }
    const chapters = links(nav).filter(href => href.startsWith(hrefFor('systems')) && href !== hrefFor('systems'));
    if (chapters.join('\n') !== manual.map(item => hrefFor(item.slug)).join('\n')) {
      failures.push(slug + ': manual sidebar is missing, incomplete or contains other systems');
    }
    for (const [rel, target] of Object.entries(adjacentPages(slug))) {
      const tag = page.match(new RegExp('<a\\b[^>]*\\brel="' + rel + '"[^>]*>'))?.[0] || '';
      if (links(tag)[0] !== (target ? target.link : undefined)) failures.push(slug + ': wrong ' + rel + ' chapter');
    }
  }
}
if (failures.length) { console.error([...new Set(failures)].join('\n')); process.exit(1); }
console.log('PASS: ' + routes.length + ' routes; HTML links, anchors and local assets');
