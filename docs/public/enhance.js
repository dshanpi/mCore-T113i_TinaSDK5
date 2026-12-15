// Hardware annotations use original photos, with static text as a fallback.
if (document.querySelector('[data-core-pinout-root]')) {
  import('./core-pinout.js').catch(error => console.error('Pinout controls could not be loaded', error));
}

if (document.querySelector('[data-hardware-explorer-root]')) {
  import('./hardware-explorer.js').catch(error => console.error('Hardware annotations could not be loaded', error));
}

// Mermaid is served locally, with strict rendering and a source-text fallback.
const nodes = [...document.querySelectorAll('pre.mermaid')];
if (nodes.length) {
  const sources = nodes.map(node => node.textContent);
  const script = document.createElement('script');
  script.src = new URL('./vendor/mermaid.min.js', import.meta.url).href;
  script.onload = () => {
    let pending = Promise.resolve();
    const draw = () => {
      pending = pending.then(async () => {
        nodes.forEach((node, i) => { node.textContent = sources[i]; node.removeAttribute('data-processed'); });
        window.mermaid.initialize({ startOnLoad: false, securityLevel: 'strict',
          theme: document.documentElement.dataset.theme === 'dark' ? 'dark' : 'default' });
        await window.mermaid.run({ nodes });
      }).catch(error => {
        console.error('Diagram rendering failed', error);
        nodes.forEach((node, i) => { node.textContent = sources[i]; });
      });
    };
    draw();
    new MutationObserver(draw).observe(document.documentElement, { attributes: true, attributeFilter: ['data-theme'] });
  };
  script.onerror = () => console.error('Local diagram runtime could not be loaded');
  document.head.append(script);
}
