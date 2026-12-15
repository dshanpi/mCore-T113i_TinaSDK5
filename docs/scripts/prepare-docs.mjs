// Keep source Markdown authoritative, following dshanpi/EinkOS docs integration.
import { readFileSync, writeFileSync, mkdirSync, cpSync, readdirSync, unlinkSync } from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createHash } from 'node:crypto';
import { routes, sourceRepository, sourceRef, adjacentPages } from '../routes.mjs';

const docsRoot = fileURLToPath(new URL('../', import.meta.url));
const repoRoot = path.dirname(docsRoot);
const output = path.join(docsRoot, 'src/content/docs');
export const sourcePaths = routes.map(page => path.join(repoRoot, page.source));

function generatedFiles(dir) {
  return readdirSync(dir, { withFileTypes: true }).flatMap(entry => {
    const file = path.join(dir, entry.name);
    return entry.isDirectory() ? generatedFiles(file) : [file];
  });
}

export function syncContent() {
  // Astro caches rendered Markdown by content. Include annotation dependencies
  // so changing a box or the renderer also refreshes an incremental build.
  const diagramRevision = createHash('sha256')
    .update(readFileSync(path.join(docsRoot, 'hardware-diagrams.mjs')))
    .update(readFileSync(path.join(docsRoot, 'src/plugins/hardware-explorer.mjs')))
    .digest('hex').slice(0, 16);
  const pinoutRevision = createHash('sha256')
    .update(readFileSync(path.join(docsRoot, 'data/core-pinout.json')))
    .update(readFileSync(path.join(docsRoot, 'src/plugins/core-pinout.mjs')))
    .digest('hex').slice(0, 16);
  mkdirSync(output, { recursive: true });
  const names = new Set(routes.map(page => page.slug + '.md'));
  if (names.size !== routes.length || new Set(routes.map(page => page.source)).size !== routes.length) {
    throw new Error('Duplicate route source or slug');
  }
  for (const page of routes) {
    if (!/^(?:[a-z0-9-]+\/)*[a-z0-9-]+$/.test(page.slug)) throw new Error('Invalid route slug');
  }
  // Only obsolete generated Markdown inside this dedicated output directory.
  for (const file of generatedFiles(output)) {
    if (file.endsWith('.md') && !names.has(path.relative(output, file).replaceAll('\\', '/'))) unlinkSync(file);
  }
  for (const page of routes) {
    const content = readFileSync(path.join(repoRoot, page.source), 'utf8').replace(/\r\n/g, '\n');
    const match = content.match(/^# ([^\n]+)\n/);
    if (!match) throw new Error('Expected one leading H1 in ' + page.source);
    const adjacent = adjacentPages(page.slug);
    const frontmatter = '---\ntitle: ' + JSON.stringify(page.title) +
      '\neditUrl: ' + JSON.stringify(sourceRepository + '/edit/' + sourceRef + '/' + page.source) +
      '\nprev: ' + JSON.stringify(adjacent.prev) + '\nnext: ' + JSON.stringify(adjacent.next) +
      (page.catalog ? '\ntableOfContents: false' : '') + '\n---\n';
    const target = path.join(output, page.slug + '.md');
    mkdirSync(path.dirname(target), { recursive: true });
    const diagramStamp = content.includes('data-hardware-explorer=')
      ? `\n<!-- hardware-diagram-revision: ${diagramRevision} -->\n` : '';
    const pinoutStamp = content.includes('data-core-pinout') || content.includes('data-core-internal-pins')
      ? `\n<!-- core-pinout-revision: ${pinoutRevision} -->\n` : '';
    const result = frontmatter + content.slice(match[0].length) + diagramStamp + pinoutStamp;
    let previous;
    try { previous = readFileSync(target, 'utf8'); } catch {}
    if (previous !== result) writeFileSync(target, result);
  }
}

export function prepare() {
  syncContent();
  const vendor = path.join(docsRoot, 'public/vendor');
  mkdirSync(vendor, { recursive: true });
  cpSync(path.join(docsRoot, 'node_modules/mermaid/dist/mermaid.min.js'), path.join(vendor, 'mermaid.min.js'));
}
if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) prepare();
