import test from 'node:test';
import assert from 'node:assert/strict';
import { rewriteLink, sourceForGeneratedFile } from '../source-links.mjs';
import { base, sourceRepository, sourceRef, routes, navigationFor, routeForPath } from '../routes.mjs';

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
