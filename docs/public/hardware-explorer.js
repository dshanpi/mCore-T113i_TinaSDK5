// The image, regions and descriptions are rendered at build time. This module
// only connects the existing controls; it never fetches or rewrites content.
const explorers = new Map();
const MIN_ZOOM = 1;
const MAX_ZOOM = 2.5;
const ZOOM_STEP = 0.5;

function initialize(root) {
  const viewport = root.querySelector('.hx-viewport');
  const stage = root.querySelector('.hx-stage');
  const selectors = [...root.querySelectorAll('button[data-hx-select]')];
  const chips = [...root.querySelectorAll('button.hx-chip[data-hx-select]')];
  const panels = new Map([...root.querySelectorAll('article[data-hx-panel]')]
    .map(panel => [panel.dataset.hxPanel, panel]));
  const hotspots = new Map([...root.querySelectorAll('button.hx-hotspot[data-hx-select]')]
    .map(button => [button.dataset.hxSelect, button]));
  const zoomOutput = root.querySelector('[data-hx-zoom]');
  const zoomIn = root.querySelector('[data-hx-action="zoom-in"]');
  const zoomOut = root.querySelector('[data-hx-action="zoom-out"]');
  const defaultId = root.dataset.defaultId;
  if (!viewport || !stage || !panels.has(defaultId) || !hotspots.has(defaultId)) return;

  let selectedId = defaultId;
  let zoom = MIN_ZOOM;
  let pendingFrame = 0;

  function centerSelection() {
    if (pendingFrame) cancelAnimationFrame(pendingFrame);
    pendingFrame = requestAnimationFrame(() => {
      pendingFrame = 0;
      if (zoom === MIN_ZOOM || !root.isConnected) return;
      const hotspot = hotspots.get(selectedId);
      if (!hotspot) return;
      const area = viewport.getBoundingClientRect();
      const region = hotspot.getBoundingClientRect();
      // Scroll this image viewport only; do not move the surrounding document.
      viewport.scrollTo({
        left: viewport.scrollLeft + region.left - area.left - viewport.clientLeft
          + region.width / 2 - viewport.clientWidth / 2,
        top: viewport.scrollTop + region.top - area.top - viewport.clientTop
          + region.height / 2 - viewport.clientHeight / 2,
        behavior: 'auto',
      });
    });
  }

  function select(id, center = true) {
    if (!panels.has(id) || !hotspots.has(id)) return;
    selectedId = id;
    for (const button of selectors) {
      const selected = button.dataset.hxSelect === id;
      button.setAttribute('aria-pressed', String(selected));
      button.classList.toggle('is-selected', selected);
    }
    for (const [panelId, panel] of panels) panel.hidden = panelId !== id;
    if (center) centerSelection();
  }

  function setZoom(value, center = true) {
    zoom = Math.max(MIN_ZOOM, Math.min(MAX_ZOOM, value));
    root.style.setProperty('--hx-zoom', String(zoom));
    if (zoomOutput) zoomOutput.textContent = `${Math.round(zoom * 100)}%`;
    if (zoomIn) zoomIn.disabled = zoom === MAX_ZOOM;
    if (zoomOut) zoomOut.disabled = zoom === MIN_ZOOM;
    if (center) centerSelection();
  }

  function reset() {
    if (pendingFrame) cancelAnimationFrame(pendingFrame);
    pendingFrame = 0;
    setZoom(MIN_ZOOM, false);
    select(defaultId, false);
    viewport.scrollTo({ left: 0, top: 0, behavior: 'auto' });
  }

  root.addEventListener('click', event => {
    if (!(event.target instanceof Element)) return;
    const button = event.target.closest('button');
    if (!button || button.closest('[data-hardware-explorer-root]') !== root) return;
    if (button.hasAttribute('data-hx-select')) {
      select(button.dataset.hxSelect);
      return;
    }
    switch (button.dataset.hxAction) {
      case 'zoom-in': setZoom(zoom + ZOOM_STEP); break;
      case 'zoom-out': setZoom(zoom - ZOOM_STEP); break;
      case 'reset': reset(); break;
    }
  });

  root.addEventListener('keydown', event => {
    if (!(event.target instanceof Element)
      || event.target.closest('[data-hardware-explorer-root]') !== root
      || event.altKey || event.ctrlKey || event.metaKey) return;
    if (event.key === 'Escape') {
      event.preventDefault();
      reset();
      return;
    }
    const chip = event.target.closest('button.hx-chip[data-hx-select]');
    const index = chips.indexOf(chip);
    if (index < 0) return;
    const delta = { ArrowRight: 1, ArrowDown: 1, ArrowLeft: -1, ArrowUp: -1 }[event.key];
    if (delta === undefined) return;
    event.preventDefault();
    const next = chips[(index + delta + chips.length) % chips.length];
    next.focus({ preventScroll: true });
    select(next.dataset.hxSelect);
  });

  reset();
  root.classList.add('is-ready');
  explorers.set(root, {
    centerSelection,
    dispose() {
      if (pendingFrame) cancelAnimationFrame(pendingFrame);
    },
  });
}

function removeDetachedExplorers() {
  for (const [root, explorer] of explorers) {
    if (!root.isConnected) {
      explorer.dispose();
      explorers.delete(root);
    }
  }
}

export function initHardwareExplorers() {
  removeDetachedExplorers();
  document.querySelectorAll('section[data-hardware-explorer-root]').forEach(root => {
    if (!explorers.has(root)) initialize(root);
  });
}

window.addEventListener('resize', () => {
  removeDetachedExplorers();
  for (const explorer of explorers.values()) explorer.centerSelection();
});
document.addEventListener('astro:page-load', initHardwareExplorers);
initHardwareExplorers();
