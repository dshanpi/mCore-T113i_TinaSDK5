import test from 'node:test';
import assert from 'node:assert/strict';
import { rewriteLink, sourceForGeneratedFile } from '../source-links.mjs';
import { base, sourceRepository, sourceRef, routes } from '../routes.mjs';

test('routes have unique sources and safe paths', () => {
  assert.equal(new Set(routes.map(page => page.slug)).size, routes.length);
  assert.equal(new Set(routes.map(page => page.source)).size, routes.length);
  assert.equal(routes.filter(page => page.slug === 'index').length, 1);
  for (const page of routes) assert.match(page.slug, /^(?:[a-z0-9-]+\/)*[a-z0-9-]+$/);
});
test('canonical Markdown resolves under the Pages base and preserves anchors', () => {
  assert.equal(rewriteLink('PLATFORM.md#验证范围', 'docs/OVERVIEW.md'), base + '/release-guide/#验证范围');
  assert.equal(rewriteLink('CATALOG.md', 'docs/OVERVIEW.md'), base + '/downloads/');
  assert.equal(rewriteLink('OVERVIEW.md', 'docs/PLATFORM.md'), base + '/');
  assert.equal(rewriteLink('../README.md', 'docs/demo-r6.md'), base + '/hdmi-project/');
});
test('nested historical pages keep source Markdown links', () => {
  assert.equal(rewriteLink('wireless.md', 'docs/lt9611-handoff.md'), base + '/wireless/');
  assert.equal(sourceForGeneratedFile('/repo/docs/src/content/docs/history/drive.md'), 'docs/drive.md');
  assert.equal(sourceForGeneratedFile('C:\\repo\\docs\\src\\content\\docs\\history\\drive.md'), 'docs/drive.md');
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
