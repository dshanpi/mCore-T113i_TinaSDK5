import { hardwareDiagrams } from '../../hardware-diagrams.mjs';
import { base } from '../../routes.mjs';

const escape = value => String(value).replaceAll('&', '&amp;').replaceAll('<', '&lt;')
  .replaceAll('>', '&gt;').replaceAll('"', '&quot;').replaceAll("'", '&#39;');

export function renderHardwareExplorer(key, instance = 1) {
  const diagram = hardwareDiagrams[key];
  if (!diagram) throw new Error('Unknown hardware diagram: ' + key);
  const prefix = `hx-${key}-${instance}`;
  const ids = new Set();
  for (const item of diagram.items) {
    const [x, y, width, height] = item.box;
    if (!/^[a-z0-9-]+$/.test(item.id) || ids.has(item.id) || item.box.length !== 4 ||
        !item.box.every(Number.isFinite) || x < 0 || y < 0 || width <= 0 || height <= 0 ||
        x + width > 100 || y + height > 100 || !item.href.startsWith(base + '/')) {
      throw new Error('Invalid hardware annotation: ' + key + '/' + item.id);
    }
    ids.add(item.id);
  }
  if (!ids.has(diagram.defaultId)) throw new Error('Missing default hardware annotation');
  const image = base + '/' + diagram.image;
  const selected = item => item.id === diagram.defaultId;
  const hotspots = diagram.items.map(item => {
    const [x, y, width, height] = item.box;
    return `<button type="button" class="hx-hotspot" data-hx-select="${escape(item.id)}"
      aria-label="查看${escape(item.label)}" aria-pressed="${selected(item)}"
      aria-controls="${prefix}-${item.id}" title="${escape(item.label)}"
      style="left:${x}%;top:${y}%;width:${width}%;height:${height}%">
      <span>${escape(item.short)}</span></button>`;
  }).join('');
  const panels = diagram.items.map(item => `<article data-hx-panel="${escape(item.id)}"
    id="${prefix}-${item.id}"${selected(item) ? '' : ' hidden'}>
    <p class="hx-selection">当前选中</p>
    <h4>${escape(item.label)}</h4>
    <p class="hx-summary">${escape(item.summary)}</p>
    <dl>${item.details.map(detail => `<div><dt>${escape(detail.term)}</dt><dd>${escape(detail.value)}</dd></div>`).join('')}</dl>
    <a class="hx-guide" href="${escape(item.href)}">${escape(item.linkLabel)}</a>
  </article>`).join('');
  const chips = diagram.items.map(item => `<button type="button" class="hx-chip"
    data-hx-select="${escape(item.id)}" aria-pressed="${selected(item)}" aria-controls="${prefix}-${item.id}">
    ${escape(item.short)}</button>`).join('');
  return `<section class="hardware-explorer not-content" data-hardware-explorer-root="${escape(key)}"
    data-default-id="${escape(diagram.defaultId)}" aria-label="${escape(diagram.title)}">
    <div class="hx-toolbar">
      <div><strong>${escape(diagram.title)}</strong><p>点击图中方框或下方名称，查看对应说明。</p></div>
      <div class="hx-tools">
        <div class="hx-zoom-controls" role="group" aria-label="图片缩放">
          <button type="button" data-hx-action="zoom-out" aria-label="缩小图片" disabled>−</button>
          <output data-hx-zoom aria-label="缩放比例">100%</output>
          <button type="button" data-hx-action="zoom-in" aria-label="放大图片">＋</button>
          <button type="button" data-hx-action="reset">全图</button>
        </div>
        <a href="${escape(image)}" target="_blank" rel="noopener">查看原图</a>
      </div>
    </div>
    <div class="hx-main">
      <div class="hx-viewport" aria-label="${escape(diagram.title)}图片区域">
        <div class="hx-stage">
          <img src="${escape(image)}" alt="${escape(diagram.alt)}" width="1600" height="1600" decoding="async" />
          <div class="hx-overlay" role="group" aria-label="点击实物位置查看详情">${hotspots}</div>
        </div>
      </div>
      <div class="hx-detail-wrap" aria-live="polite" aria-atomic="true">${panels}</div>
    </div>
    <div class="hx-picker" role="group" aria-label="按名称选择接口或器件">${chips}</div>
    <p class="hx-help">也可用 Tab 选择方框，回车确认；下方名称支持方向键切换，Esc 返回全图。框选位置用于识别器件，针脚方向以原理图为准。</p>
    <noscript><p>当前未启用 JavaScript，可查看原图及下方接口表。</p></noscript>
  </section>`;
}
