import { readFileSync } from 'node:fs';
import { base } from '../../routes.mjs';

const escape = value => String(value ?? '').replaceAll('&', '&amp;').replaceAll('<', '&lt;')
  .replaceAll('>', '&gt;').replaceAll('"', '&quot;').replaceAll("'", '&#39;');
const labels = { gpio: 'GPIO / 复用', ground: 'GND', power: '电源', analog: '模拟', usb: 'USB', system: '系统控制', unmarked: '未标注' };
const groups = [
  ['uart', 'UART', /UART/i], ['spi', 'SPI', /SPI|DBI/i], ['i2c', 'I²C / TWI', /TWI|I2C/i],
  ['pwm', 'PWM', /PWM/i], ['display', '显示 / TV', /LCD|LVDS|DSI|TVOUT/i], ['sd', 'SD / SDIO', /SDC|SDIO/i],
  ['camera', '视频输入', /CSI|TVIN/i],
  ['audio', '音频 / I²S', /I2S|PCM|DMIC|OWA|MIC|LINE|HPOUT|HPIN|HP-DET|FMIN|HBIAS|MBIAS|AUDIO/i],
  ['usb', 'USB', /USB/i], ['adc', 'ADC / 触摸', /GPADC|LRADC|TP[_-]/i],
  ['ethernet', '以太网', /RGMII|RMII|EMAC|GMAC|PHY/i], ['irq', '外部中断', /EINT/i],
];
const edges = [
  { value: 1, label: '右边沿', range: '1–35', direction: '从下往上 ↑', box: [81, 19, 3, 62] },
  { value: 2, label: '上边沿', range: '36–70', direction: '从右往左 ←', box: [19, 15.5, 62, 3] },
  { value: 3, label: '左边沿', range: '71–105', direction: '从上往下 ↓', box: [16, 19, 3, 62] },
  { value: 4, label: '下边沿', range: '106–140', direction: '从左往右 →', box: [19, 81, 62, 3] },
];

function loadData() {
  const data = JSON.parse(readFileSync(new URL('../../data/core-pinout.json', import.meta.url), 'utf8'));
  if (data.pins.length !== 140 || data.pins.some((pin, i) => pin.number !== i + 1)) {
    throw new Error('Core pinout must contain exactly J1 pads 1 through 140');
  }
  return data;
}
const funcText = pin => pin.functions.filter(fn => fn.name).map(fn => `F${fn.mode}: ${fn.name}`).join(' · ');
const searchText = pin => [pin.number, pin.connector, pin.socPin, pin.signal, pin.originalSignal,
  pin.normalizedSignal, pin.bank, labels[pin.type], pin.cpuBall, funcText(pin), pin.note].filter(Boolean).join(' ');
const functionMarkup = pin => pin.functions.filter(fn => fn.name).map(fn =>
  `<span class="cp-mux"><small>F${escape(fn.mode)}</small> ${escape(fn.name)}</span>`).join('') || `<span class="cp-muted">${pin.socPin ? '源表复用项缺失' : '源表未列 GPIO 复用'}</span>`;

export function renderCorePinout() {
  const data = loadData();
  const banks = [...new Set(data.pins.map(pin => pin.bank).filter(Boolean))].sort();
  const types = Object.entries(labels).filter(([type]) => data.pins.some(pin => pin.type === type));
  const rows = data.pins.map(pin => {
    const text = searchText(pin);
    const functionSource = [pin.signal, pin.originalSignal, pin.normalizedSignal, funcText(pin)].filter(Boolean).join(' ');
    const categories = groups.filter(([, , pattern]) => pattern.test(functionSource)).map(([key]) => key).join(' ');
    const csv = [pin.number, pin.socPin ?? '', pin.signal ?? '', pin.normalizedSignal ?? '', labels[pin.type],
      pin.cpuBall ?? '', funcText(pin), `${pin.sourceSheet}:${pin.sourceRow}`];
    return `<tr data-cp-row data-number="${pin.number}" data-edge="${Math.ceil(pin.number / 35)}"
      data-type="${escape(pin.type)}" data-bank="${escape(pin.bank)}" data-functions="${categories}"
      data-search="${escape(text)}" data-csv="${escape(JSON.stringify(csv))}">
      <th scope="row"><button type="button" data-cp-pin="${pin.number}" aria-label="查看 J1 第 ${pin.number} 脚详情">${pin.number}</button></th>
      <td><strong>${escape(pin.socPin || '—')}</strong></td>
      <td><code>${escape(pin.signal || '未标注')}</code>${pin.normalizedSignal && pin.normalizedSignal !== pin.signal ? `<small class="cp-original">${escape(pin.normalizedSignal)}</small>` : ''}</td>
      <td><span class="cp-type cp-type-${escape(pin.type)}">${escape(labels[pin.type] || pin.type)}</span></td>
      <td><div class="cp-functions">${functionMarkup(pin)}</div></td>
    </tr>`;
  }).join('');
  const details = data.pins.map(pin => `<template data-cp-detail="${pin.number}">
    <h3 id="cp-dialog-title">J1.${pin.number} · ${escape(pin.socPin || pin.signal || '未标注')}</h3>
    <dl><div><dt>焊盘位置</dt><dd>${edges[Math.ceil(pin.number / 35) - 1].label}，J1 第 ${pin.number} 脚</dd></div>
      <div><dt>原焊盘功能 / 网络</dt><dd>${escape(pin.originalSignal || '源表未标注')}</dd></div>
      <div><dt>原复用功能 / 引脚名</dt><dd>${escape(pin.normalizedSignal || '源表未标注')}</dd></div>
      <div><dt>SoC GPIO / 球号</dt><dd>${escape(pin.socPin || '非 GPIO / 未标注')} / ${escape(pin.cpuBall || '未在源表列出')}</dd></div>
      <div><dt>来源位置</dt><dd>${escape(pin.sourceSheet)}，第 ${pin.sourceRow} 行</dd></div>
      ${pin.note ? `<div><dt>资料备注</dt><dd>${escape(pin.note)}</dd></div>` : ''}</dl>
    <h4>源表列出的复用功能</h4>
    <div class="cp-functions">${functionMarkup(pin)}</div>
    <p class="cp-muted">Function 编号保留源表含义，不代表当前镜像已启用。使用前还需核对底板连接、供电域与设备树占用。</p>
    <a href="${base}/hardware/mcore-t113iw-core-v1.pdf#page=4" target="_blank" rel="noopener">对照核心板原理图第 4 页</a>
  </template>`).join('');
  const filters = `<div class="cp-controls">
    <div class="cp-search-row"><label>搜索焊盘、GPIO、网络名或复用功能
      <input type="search" data-cp-search placeholder="例如：PD22、UART0、LVDS、140" autocomplete="off" aria-controls="cp-table" /></label>
      <button type="button" data-cp-reset>重置筛选</button><button type="button" data-cp-export>导出当前结果 CSV</button></div>
    <div class="cp-selects"><label>邮票孔位置<select data-cp-select="edge"><option value="all">全部 140 脚</option>${edges.map(e => `<option value="${e.value}">${e.label} ${e.range}</option>`).join('')}</select></label>
      <label>信号类别<select data-cp-select="type"><option value="all">全部类别</option>${types.map(([key, name]) => `<option value="${key}">${name}</option>`).join('')}</select></label>
      <label>GPIO 组<select data-cp-select="bank"><option value="all">全部 GPIO 组</option>${banks.map(bank => `<option value="${escape(bank)}">${escape(bank)}</option>`).join('')}</select></label></div>
    <div class="cp-functional" role="group" aria-label="按复用功能筛选"><button type="button" data-cp-function="all" aria-pressed="true">全部功能</button>${groups.map(([key, label]) => `<button type="button" data-cp-function="${key}" aria-pressed="false">${label}</button>`).join('')}</div>
  </div>`;
  return `<section class="core-pinout not-content" data-core-pinout-root aria-label="核心板 140 脚交互查询">
    <div class="cp-overview"><div class="cp-photo">
      <img src="${base}/images/mcore-t113iw-core-board.png" width="1600" height="1600" alt="核心板正面：右上角 35、左上角 70、左下角 105、右下角 140，四边各 35 个焊盘" />
      ${edges.map(e => `<button class="cp-edge-band" type="button" data-cp-edge="${e.value}" aria-label="筛选${e.label} ${e.range} 脚" aria-pressed="false" style="left:${e.box[0]}%;top:${e.box[1]}%;width:${e.box[2]}%;height:${e.box[3]}%"><span>${e.range}</span></button>`).join('')}
    </div><div class="cp-edge-list"><strong>看实物，选一边</strong><p>按此图正面朝向，点击边框或下方位置卡片，联动筛选引脚表。</p>
      ${edges.map(e => `<button type="button" data-cp-edge="${e.value}" aria-pressed="false"><strong>${e.label} · ${e.range}</strong><span>${e.direction} · 35 个焊盘</span></button>`).join('')}
      <a href="${base}/hardware/mcore-t113iw-core-v1.pdf#page=4" target="_blank" rel="noopener">对照原理图 J1 的 140 个焊盘</a>
    </div></div>
    ${filters}
    <p class="cp-result" role="status" aria-live="polite"><output data-cp-count>当前显示 140 / 140 个引脚</output>。点击蓝绿色脚号查看详细来源。</p>
    <div class="cp-table-scroll" role="region" aria-label="完整引脚表，可横向滚动" tabindex="0"><table id="cp-table"><caption>mCore-T113iW J1 邮票孔与 SoC 复用功能</caption>
      <thead><tr><th scope="col">J1 脚号</th><th scope="col">GPIO</th><th scope="col">核心板网络 / 原功能</th><th scope="col">类别</th><th scope="col">Function 复用功能</th></tr></thead><tbody>${rows}</tbody></table></div>
    <p data-cp-empty hidden>没有匹配的引脚。请减少筛选条件，或点击“重置筛选”。</p>
    <dialog data-cp-dialog aria-labelledby="cp-dialog-title"><button type="button" data-cp-close aria-label="关闭引脚详情">关闭 ×</button><div data-cp-dialog-content></div></dialog>${details}
    <noscript><p>JavaScript 未启用，完整表格仍可阅读；也可下载原始 XLSX 表格。</p></noscript>
  </section>`;
}

export function renderInternalPins() {
  const data = loadData();
  return `<div class="cp-table-scroll"><table><caption>源表中的板内未引出 GPIO（${data.internalPins.length} 项）</caption><thead><tr><th>GPIO</th><th>板内用途</th><th>复用功能</th></tr></thead><tbody>${data.internalPins.map(pin => `<tr><th scope="row">${escape(pin.socPin)}</th><td>${escape(pin.signal || pin.originalSignal || '源表未标注')}</td><td>${escape(funcText(pin)) || '源表未列出'}</td></tr>`).join('')}</tbody></table></div>`;
}
