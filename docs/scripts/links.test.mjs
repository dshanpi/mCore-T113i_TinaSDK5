import test from 'node:test';
import assert from 'node:assert/strict';
import { rewriteLink, sourceForGeneratedFile } from '../source-links.mjs';
import { base, sourceRepository, sourceRef, routes, navigationFor, routeForPath,
  adjacentPages, categories, contexts, hrefFor } from '../routes.mjs';

test('routes have unique sources and safe paths', () => {
  assert.equal(new Set(routes.map(page => page.slug)).size, routes.length);
  assert.equal(new Set(routes.map(page => page.source)).size, routes.length);
  assert.equal(routes.filter(page => page.slug === 'index').length, 1);
  for (const page of routes) assert.match(page.slug, /^(?:[a-z0-9-]+\/)*[a-z0-9-]+$/);
});
test('canonical Markdown resolves under the Pages base and preserves anchors', () => {
  assert.equal(rewriteLink('PLATFORM.md#验证范围', 'docs/OVERVIEW.md'), base + '/maintain/releases/#验证范围');
  assert.equal(rewriteLink('CATALOG.md', 'docs/OVERVIEW.md'), base + '/systems/');
  assert.equal(rewriteLink('OVERVIEW.md', 'docs/PLATFORM.md'), base + '/');
  assert.equal(rewriteLink('../README.md', 'docs/demo-r6.md'), base + '/systems/hdmi-carplay/technical/project/');
});
test('nested historical pages keep source Markdown links', () => {
  assert.equal(rewriteLink('wireless.md', 'docs/lt9611-handoff.md'), base + '/systems/hdmi-carplay/technical/wireless/');
  assert.equal(sourceForGeneratedFile('/repo/docs/src/content/docs/systems/lvds/history/drive.md'), 'docs/drive.md');
  assert.equal(sourceForGeneratedFile('C:\\repo\\docs\\src\\content\\docs\\systems\\lvds\\history\\drive.md'), 'docs/drive.md');
});
test('source links use selected revision and static assets stay on site', () => {
  assert.equal(rewriteLink('../scripts/apply_overlay.sh', 'docs/PLATFORM.md'), sourceRepository + '/blob/' + sourceRef + '/scripts/apply_overlay.sh');
  assert.equal(rewriteLink('public/example.svg', 'docs/PLATFORM.md'), base + '/example.svg');
});
test('anchors and external protocols stay unchanged', () => {
  for (const url of ['#当前状态', 'https://github.com/dshanpi/EinkOS', 'mailto:docs@example.com']) {
    assert.equal(rewriteLink(url, 'docs/OVERVIEW.md'), url);
  }
});
test('links cannot escape repository paths', () => {
  assert.throws(() => rewriteLink('../../outside.md', 'docs/PLATFORM.md'), /escapes repository/);
  assert.throws(() => rewriteLink('/outside.md', 'docs/PLATFORM.md'), /escapes repository/);
});

test('a system tutorial keeps navigation within that system', () => {
  const current = routeForPath(base + '/systems/hdmi-carplay/install/');
  assert.equal(current.scope, 'hdmi');
  const links = navigationFor(current.scope).map(page => page.slug);
  assert.ok(links.includes('systems/hdmi-carplay/wiring'));
  assert.ok(links.includes('systems/hdmi-carplay/downloads'));
  assert.ok(links.every(slug => slug.startsWith('systems/hdmi-carplay')));
  assert.ok(navigationFor('lvds').every(page => page.slug.startsWith('systems/lvds')));
  const systemNames = navigationFor('systems').map(page => page.navTitle);
  assert.ok(systemNames.includes('HDMI CarPlay 系统'));
  assert.ok(systemNames.includes('M238 LVDS 显示系统'));
  assert.equal(new Set(systemNames).size, systemNames.length);
});

test('legacy source links enter the correct manual from nested pages', () => {
  assert.equal(rewriteLink('../../INSTALL.md', 'docs/systems/lvds/index.md'), base + '/systems/hdmi-carplay/install/');
  assert.equal(rewriteLink('../../hardware/lt9611.md', 'docs/systems/hdmi-carplay/wiring.md'), base + '/hardware/lt9611/');
});

const d320 = 'systems/d320-carplay';
test('D320 hardware, CarPlay scenario and manual have separate entry points', () => {
  assert.equal(routeForPath(hrefFor('hardware/d320fpc2403')).scope, 'hardware');
  assert.equal(routeForPath(hrefFor('scenarios/carplay')).scope, 'scenarios');
  assert.equal(contexts.d320.back, 'systems');
  assert.deepEqual(categories.filter(item => item.scopes.includes('d320')).map(item => item.slug), ['systems']);
  assert.ok(navigationFor('systems').some(page => page.slug === d320 && /D320/i.test(page.navTitle)));
  assert.equal(rewriteLink('../systems/d320-carplay/index.md', 'docs/scenarios/carplay.md'), hrefFor(d320));
  assert.equal(rewriteLink('../../hardware/d320fpc2403.md', 'docs/systems/d320-carplay/wiring.md'),
    hrefFor('hardware/d320fpc2403'));
});

test('D320 chapters, sidebar and both directions of pagination stay in the DSI manual', () => {
  const chapters = ['index', 'wiring', 'downloads', 'install', 'quickstart', 'use',
    'troubleshooting', 'development', 'build', 'validation'];
  const slugs = chapters.map(name => name === 'index' ? d320 : d320 + '/' + name);
  assert.deepEqual(navigationFor('d320').map(page => page.slug), slugs);
  for (const [i, slug] of slugs.entries()) {
    const page = routeForPath(hrefFor(slug));
    assert.equal(page.scope, 'd320');
    assert.equal(page.source, 'docs/' + d320 + '/' + chapters[i] + '.md');
    const { prev, next } = adjacentPages(slug);
    assert.equal(prev && prev.link, i === 0 ? false : hrefFor(slugs[i - 1]), slug + ' prev');
    assert.equal(next && next.link, i === slugs.length - 1 ? false : hrefFor(slugs[i + 1]), slug + ' next');
  }
});

test('KVM Display hardware and scenario route into an isolated receiver manual', () => {
  const root = 'systems/kvm-display';
  const chapters = ['index', 'first-run', 'wiring', 'downloads', 'install', 'quickstart', 'use', 'development', 'validation'];
  const slugs = chapters.map(name => name === 'index' ? root : root + '/' + name);
  assert.equal(contexts.kvm.back, 'systems');
  assert.deepEqual(categories.filter(item => item.scopes.includes('kvm')).map(item => item.slug), ['systems']);
  assert.equal(routeForPath(hrefFor('scenarios/kvm-display')).scope, 'scenarios');
  assert.ok(navigationFor('systems').some(page => page.slug === root));
  assert.deepEqual(navigationFor('kvm').map(page => page.slug), slugs);
  assert.equal(rewriteLink('../../systems/kvm-display/index.md', 'docs/scenarios/kvm-display/index.md'), hrefFor(root));
  for (const [i, slug] of slugs.entries()) {
    const page = routeForPath(hrefFor(slug));
    assert.equal(page.scope, 'kvm');
    assert.equal(page.source, 'docs/' + root + '/' + chapters[i] + '.md');
    const { prev, next } = adjacentPages(slug);
    assert.equal(prev && prev.link, i === 0 ? false : hrefFor(slugs[i - 1]), slug + ' prev');
    assert.equal(next && next.link, i === slugs.length - 1 ? false : hrefFor(slugs[i + 1]), slug + ' next');
  }
});
