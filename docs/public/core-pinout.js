// All pin definitions are rendered from the checked-in source table at build
// time. Filtering and CSV export operate on that same DOM; no remote fetches.
const initialized = new WeakSet();
const CSV_HEADERS = ['J1焊盘', 'GPIO', '网络名', '原引脚功能', '类别', 'CPU球号', '复用功能', '源表行'];

function csvCell(value) {
  let text = value == null ? '' : String(value);
  // Quoting alone does not stop spreadsheet applications evaluating formulas.
  if (/^\s*[=+\-@]/.test(text) || /^[\t\r\n]/.test(text)) text = "'" + text;
  return '"' + text.replaceAll('"', '""') + '"';
}

function initialize(root) {
  const search = root.querySelector('input[data-cp-search]');
  const selects = new Map([...root.querySelectorAll('select[data-cp-select]')]
    .map(select => [select.dataset.cpSelect, select]));
  const functionButtons = [...root.querySelectorAll('button[data-cp-function]')];
  const edgeButtons = [...root.querySelectorAll('button[data-cp-edge]')];
  const count = root.querySelector('[data-cp-count]');
  const exportButton = root.querySelector('button[data-cp-export]');
  const empty = root.querySelector('[data-cp-empty]');
  const dialog = root.querySelector('dialog[data-cp-dialog]');
  const dialogContent = dialog?.querySelector('[data-cp-dialog-content]');
  const templates = new Map([...root.querySelectorAll('template[data-cp-detail]')]
    .map(template => [template.dataset.cpDetail, template]));
  if (!search || !selects.has('edge') || !selects.has('type') || !selects.has('bank')) return;

  let rows;
  try {
    rows = [...root.querySelectorAll('tr[data-cp-row]')].map(element => {
      const csv = JSON.parse(element.dataset.csv);
      if (!Array.isArray(csv) || csv.length !== CSV_HEADERS.length) throw new Error('Invalid CSV row');
      return {
        element,
        number: Number(element.dataset.number),
        edge: element.dataset.edge || '',
        type: element.dataset.type || '',
        bank: element.dataset.bank || '',
        search: (element.dataset.search || '').toLocaleLowerCase(),
        functions: new Set((element.dataset.functions || '').split(/\s+/).filter(Boolean)),
        csv,
      };
    });
  } catch (error) {
    console.error('Core pinout controls could not initialize', error);
    return; // Keep the full server-rendered table available.
  }
  if (!rows.length) return;

  let activeFunction = functionButtons.find(button => button.getAttribute('aria-pressed') === 'true')
    ?.dataset.cpFunction || 'all';
  let visibleRows = rows;
  let dialogTrigger = null;

  function selected(name) {
    return selects.get(name)?.value || 'all';
  }

  function update() {
    const terms = search.value.trim().toLocaleLowerCase().split(/\s+/).filter(Boolean);
    const filters = { edge: selected('edge'), type: selected('type'), bank: selected('bank') };
    visibleRows = rows.filter(row => {
      const show = Object.entries(filters).every(([key, value]) => value === 'all' || row[key] === value)
        && (activeFunction === 'all' || row.functions.has(activeFunction))
        && terms.every(term => /^\d+$/.test(term) ? row.number === Number(term) : row.search.includes(term));
      row.element.hidden = !show;
      return show;
    });
    for (const button of functionButtons) {
      const selected = button.dataset.cpFunction === activeFunction;
      button.setAttribute('aria-pressed', String(selected));
      button.classList.toggle('is-selected', selected);
    }
    for (const button of edgeButtons) {
      const selected = button.dataset.cpEdge === filters.edge;
      button.setAttribute('aria-pressed', String(selected));
      button.classList.toggle('is-selected', selected);
    }
    if (count) count.textContent = `当前显示 ${visibleRows.length} / ${rows.length} 个引脚`;
    if (empty) empty.hidden = visibleRows.length !== 0;
    if (exportButton) {
      exportButton.disabled = visibleRows.length === 0;
      exportButton.textContent = `导出 CSV (${visibleRows.length})`;
    }
  }

  function reset() {
    search.value = '';
    activeFunction = 'all';
    for (const select of selects.values()) {
      select.value = [...select.options].some(option => option.value === 'all') ? 'all' : '';
    }
    update();
  }

  function exportCsv() {
    if (!visibleRows.length) return;
    const text = '\uFEFF' + [CSV_HEADERS, ...visibleRows.map(row => row.csv)]
      .map(row => row.map(csvCell).join(',')).join('\r\n') + '\r\n';
    const url = URL.createObjectURL(new Blob([text], { type: 'text/csv;charset=utf-8' }));
    const link = document.createElement('a');
    link.href = url;
    link.download = `mcore-t113iw-pinout-${visibleRows.length}.csv`;
    link.hidden = true;
    root.append(link);
    link.click();
    link.remove();
    // Leave the blob alive long enough for the browser download to consume it.
    window.setTimeout(() => URL.revokeObjectURL(url), 1000);
  }

  search.addEventListener('input', update);
  for (const select of selects.values()) select.addEventListener('change', update);
  root.addEventListener('click', event => {
    if (!(event.target instanceof Element)) return;
    const button = event.target.closest('button');
    if (!button || button.closest('[data-core-pinout-root]') !== root) return;
    if (button.hasAttribute('data-cp-function')) {
      activeFunction = button.dataset.cpFunction;
      update();
    } else if (button.hasAttribute('data-cp-edge')) {
      selects.get('edge').value = button.dataset.cpEdge;
      update();
    } else if (button.hasAttribute('data-cp-reset')) {
      reset();
    } else if (button.hasAttribute('data-cp-export')) {
      exportCsv();
    } else if (button.hasAttribute('data-cp-pin')) {
      const template = templates.get(button.dataset.cpPin);
      if (!dialog || !dialogContent || !template) return;
      dialogTrigger = button;
      dialogContent.replaceChildren(template.content.cloneNode(true));
      if (!dialog.open) dialog.showModal();
    } else if (button.hasAttribute('data-cp-close') && dialog?.open) {
      dialog.close();
    }
  });
  dialog?.addEventListener('close', () => {
    if (dialogTrigger?.isConnected) dialogTrigger.focus({ preventScroll: true });
    dialogTrigger = null;
  });

  update();
  root.classList.add('is-ready');
  initialized.add(root);
}

export function initCorePinouts() {
  document.querySelectorAll('[data-core-pinout-root]').forEach(root => {
    if (!initialized.has(root)) initialize(root);
  });
}

document.addEventListener('astro:page-load', initCorePinouts);
if (document.readyState === 'loading') {
  document.addEventListener('DOMContentLoaded', initCorePinouts, { once: true });
} else {
  initCorePinouts();
}
