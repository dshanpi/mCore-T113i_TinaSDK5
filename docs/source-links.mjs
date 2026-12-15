// Adapted to this repository from the EinkOS canonical-Markdown site approach.
import path from 'node:path';
import { base, sourceRepository, routes, sourceRef } from './routes.mjs';

export function rewriteLink(url, source) {
  if (/^([a-z][a-z0-9+.-]*:|#|\/\/)/i.test(url)) return url;
  const [, pathname, suffix] = url.match(/^([^?#]*)(.*)$/);
  const target = path.posix.normalize(path.posix.join(path.posix.dirname(source), pathname));
  if (pathname.startsWith('/') || target.startsWith('../') || path.posix.isAbsolute(target)) {
    throw new Error('Link escapes repository: ' + source + ' -> ' + url);
  }
  const page = routes.find(item => item.source === target || item.aliases?.includes(target));
  if (page) return base + '/' + (page.slug === 'index' ? '' : page.slug + '/') + suffix;
  if (target.startsWith('docs/public/')) return base + '/' + target.slice('docs/public/'.length) + suffix;
  return sourceRepository + '/blob/' + sourceRef + '/' + target.split('/').map(encodeURIComponent).join('/') + suffix;
}

export function sourceForGeneratedFile(file) {
  const normalized = String(file).replaceAll('\\', '/');
  const slug = normalized.split('/src/content/docs/')[1]?.replace(/\.md$/, '');
  return routes.find(item => item.slug === slug)?.source;
}
