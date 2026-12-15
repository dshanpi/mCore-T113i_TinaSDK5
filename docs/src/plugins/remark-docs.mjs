import { visit } from 'unist-util-visit';
import { rewriteLink, sourceForGeneratedFile } from '../../source-links.mjs';
import { renderHardwareExplorer } from './hardware-explorer.mjs';
import { renderCorePinout, renderInternalPins } from './core-pinout.mjs';

const escapeHtml = value => value.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;');
export function remarkDocs() {
  return (tree, file) => {
    const source = sourceForGeneratedFile(file.path);
    if (!source) return;
    let explorerCount = 0;
    visit(tree, (node, index, parent) => {
      if (node.type === 'code' && node.lang === 'mermaid' && parent && index !== undefined) {
        parent.children[index] = { type: 'html', value: '<pre class="mermaid">' + escapeHtml(node.value) + '</pre>' };
      } else if ((node.type === 'link' || node.type === 'image' || node.type === 'definition') && node.url) {
        node.url = rewriteLink(node.url, source);
      } else if (node.type === 'html') {
        if (node.value.trim() === '<div data-core-pinout></div>') {
          node.value = renderCorePinout();
          return;
        }
        if (node.value.trim() === '<div data-core-internal-pins></div>') {
          node.value = renderInternalPins();
          return;
        }
        const explorer = node.value.trim().match(/^<div data-hardware-explorer="([a-z0-9-]+)"><\/div>$/);
        if (explorer) {
          node.value = renderHardwareExplorer(explorer[1], ++explorerCount);
          return;
        }
        node.value = node.value.replace(/\b(src|href|data-src)="([^"]+)"/g,
          (_, attribute, url) => attribute + '="' + rewriteLink(url, source) + '"');
      }
    });
  };
}
