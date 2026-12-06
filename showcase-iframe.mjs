/** Rotates official three.js demo pages inside the viewport iframe (double-buffer preload). */
const SLIDE_MS = 100_000;
const CACHE_TAG = 'v=183';

const DEMOS = [
  { id: 'sky', title: 'Sky + sun shader', src: 'demos/sky.html' },
  { id: 'skinning', title: 'Additive skinning (Xbot)', src: 'demos/skinning.html' },
  { id: 'volumetric', title: 'Volumetric rect lights', src: 'demos/volumetric.html' },
  { id: 'jolt', title: 'Jolt physics instancing', src: 'demos/jolt.html' },
];

const viewport = document.getElementById('demo-viewport-frame');
let activeFrame = document.getElementById('demo-iframe');
const loadingEl = document.getElementById('demo-loading');

const hud = {
  title: document.getElementById('demo-title'),
  hint: document.getElementById('demo-hint'),
  timer: document.getElementById('demo-timer'),
  dots: document.getElementById('demo-dots'),
  prev: document.getElementById('demo-prev'),
  next: document.getElementById('demo-next'),
  pause: document.getElementById('demo-pause'),
};

let preloadFrame = null;
let index = 0;
let deadline = Date.now() + SLIDE_MS;
let paused = false;
let tickIv;

/** Index currently loaded (or loading) in the hidden preload iframe. */
let preloadIndex = null;
let preloadReady = false;
/** Slide the user requested; applied when preload finishes. */
let pendingIndex = null;

function demoUrl(src) {
  return `${src}${src.includes('?') ? '&' : '?'}${CACHE_TAG}`;
}

function ensurePreloadFrame() {
  if (preloadFrame || !viewport || !activeFrame) return;
  preloadFrame = document.createElement('iframe');
  preloadFrame.id = 'demo-iframe-preload';
  preloadFrame.title = 'Demo preload';
  preloadFrame.setAttribute('aria-hidden', 'true');
  preloadFrame.style.cssText =
    'position:absolute;inset:0;width:100%;height:100%;border:0;background:#000;opacity:0;pointer-events:none;z-index:1;';
  viewport.appendChild(preloadFrame);
  activeFrame.style.position = 'absolute';
  activeFrame.style.inset = '0';
  activeFrame.style.width = '100%';
  activeFrame.style.height = '100%';
  activeFrame.style.zIndex = '2';
  preloadFrame.addEventListener('load', onPreloadLoad);
  preloadFrame.addEventListener('error', onPreloadError);
}

function frameStylesVisible(el) {
  el.style.opacity = '1';
  el.style.pointerEvents = 'auto';
  el.style.zIndex = '2';
}

function frameStylesHidden(el) {
  el.style.opacity = '0';
  el.style.pointerEvents = 'none';
  el.style.zIndex = '1';
}

function swapFrames() {
  frameStylesHidden(activeFrame);
  frameStylesVisible(preloadFrame);
  const tmp = activeFrame;
  activeFrame = preloadFrame;
  preloadFrame = tmp;
}

function resizeFrame(el) {
  if (!el?.contentWindow || !viewport) return;
  try {
    const win = el.contentWindow;
    win.dispatchEvent(new Event('resize'));
    const r = win.renderer;
    if (r) {
      const w = viewport.clientWidth;
      const h = viewport.clientHeight;
      r.setSize(w, h);
      if (win.camera) {
        win.camera.aspect = w / h;
        win.camera.updateProjectionMatrix();
      }
    }
  } catch {
    /* same-origin demos only */
  }
}

function resizeActive() {
  resizeFrame(activeFrame);
}

function updateHudFor(i) {
  if (hud.title) hud.title.textContent = DEMOS[i].title;
  if (hud.hint) {
    hud.hint.textContent =
      'Official example in iframe — drag to orbit. Sky, volumetric, and Jolt need WebGPU (Chrome/Edge).';
  }
  renderDots();
  updateTimer();
}

function renderDots() {
  if (!hud.dots) return;
  hud.dots.innerHTML = '';
  DEMOS.forEach((d, i) => {
    const b = document.createElement('button');
    b.type = 'button';
    const activeDot = pendingIndex !== null ? pendingIndex : index;
    b.className = 'dot' + (i === activeDot ? ' active' : '');
    b.title = d.title;
    b.addEventListener('click', () => show(i));
    hud.dots.appendChild(b);
  });
}

function updateTimer() {
  if (!hud.timer) return;
  if (paused) {
    hud.timer.textContent = 'paused';
    return;
  }
  const sec = Math.max(0, Math.ceil((deadline - Date.now()) / 1000));
  const m = Math.floor(sec / 60);
  const s = sec % 60;
  hud.timer.textContent = `${m}:${String(s).padStart(2, '0')}`;
}

function queuePreload(i) {
  ensurePreloadFrame();
  const next = ((i % DEMOS.length) + DEMOS.length) % DEMOS.length;
  if (preloadIndex === next && preloadReady) return;
  preloadIndex = next;
  preloadReady = false;
  preloadFrame.removeAttribute('srcdoc');
  preloadFrame.src = demoUrl(DEMOS[next].src);
}

function applyPendingSwap() {
  if (pendingIndex === null) return;
  if (preloadIndex !== pendingIndex || !preloadReady) return;

  swapFrames();
  index = pendingIndex;
  pendingIndex = null;
  if (loadingEl) loadingEl.classList.add('hidden');
  updateHudFor(index);
  setTimeout(resizeActive, 50);
  setTimeout(resizeActive, 400);
  queuePreload(index + 1);
}

function onPreloadLoad() {
  preloadReady = true;
  if (pendingIndex !== null && preloadIndex === pendingIndex) {
    applyPendingSwap();
    return;
  }
  if (pendingIndex === null && index === preloadIndex) {
    swapFrames();
    if (loadingEl) loadingEl.classList.add('hidden');
    setTimeout(resizeActive, 50);
    setTimeout(resizeActive, 400);
    queuePreload(index + 1);
  }
}

function onPreloadError() {
  preloadReady = false;
  if (pendingIndex !== null) {
    pendingIndex = null;
    if (hud.hint) {
      hud.hint.textContent = 'Demo failed to load — open the slide in a new tab or hard-refresh.';
    }
  }
}

function show(i, { initial = false } = {}) {
  const target = ((i % DEMOS.length) + DEMOS.length) % DEMOS.length;
  if (!initial && target === index && pendingIndex === null) return;

  deadline = Date.now() + SLIDE_MS;
  if (hud.title) hud.title.textContent = DEMOS[target].title;
  if (hud.hint) {
    hud.hint.textContent =
      'Official example in iframe — drag to orbit. Sky, volumetric, and Jolt need WebGPU (Chrome/Edge).';
  }
  renderDots();
  updateTimer();

  ensurePreloadFrame();

  if (initial) {
    index = target;
    pendingIndex = null;
    if (loadingEl) loadingEl.classList.remove('hidden');
    activeFrame.removeAttribute('srcdoc');
    activeFrame.src = demoUrl(DEMOS[target].src);
    preloadIndex = target;
    preloadReady = false;
    activeFrame.addEventListener(
      'load',
      () => {
        if (loadingEl) loadingEl.classList.add('hidden');
        setTimeout(resizeActive, 50);
        setTimeout(resizeActive, 400);
        queuePreload(index + 1);
      },
      { once: true },
    );
    activeFrame.addEventListener(
      'error',
      () => {
        if (loadingEl) loadingEl.classList.add('hidden');
        if (hud.hint) hud.hint.textContent = 'Demo failed to load — hard-refresh the page.';
      },
      { once: true },
    );
    return;
  }

  pendingIndex = target;

  if (preloadIndex === target && preloadReady) {
    applyPendingSwap();
    return;
  }

  preloadIndex = target;
  preloadReady = false;
  preloadFrame.removeAttribute('srcdoc');
  preloadFrame.src = demoUrl(DEMOS[target].src);
}

function startTicker() {
  clearInterval(tickIv);
  tickIv = setInterval(() => {
    updateTimer();
    if (!paused && Date.now() >= deadline) show(index + 1);
  }, 1000);
}

if (viewport) {
  ensurePreloadFrame();
  new ResizeObserver(() => resizeActive()).observe(viewport);
}

hud.next?.addEventListener('click', () => show(index + 1));
hud.prev?.addEventListener('click', () => show(index - 1));
hud.pause?.addEventListener('click', () => {
  paused = !paused;
  if (hud.pause) hud.pause.textContent = paused ? 'Play' : 'Pause';
  if (!paused) deadline = Date.now() + Math.max(5000, deadline - Date.now());
  updateTimer();
});

show(0, { initial: true });
startTicker();