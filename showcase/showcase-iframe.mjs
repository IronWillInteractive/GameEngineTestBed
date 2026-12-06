/** Rotates official three.js demo pages inside the viewport iframe (double-buffer preload). */
const SLIDE_MS = 100_000;
const CACHE_TAG = 'v=184';
const LOAD_TIMEOUT_MS = 45_000;
const NAV_DEBOUNCE_MS = 250;

const DEMOS = [
  { id: 'sky', title: 'Sky + sun shader', src: 'demos/sky.html' },
  { id: 'skinning', title: 'Additive skinning (Xbot)', src: 'demos/skinning.html' },
  { id: 'volumetric', title: 'Volumetric rect lights', src: 'demos/volumetric.html' },
  { id: 'jolt', title: 'Jolt physics instancing', src: 'demos/jolt.html' },
];

if (!DEMOS.length) {
  console.error('showcase-iframe: DEMOS list is empty');
}

const viewport = document.getElementById('demo-viewport-frame');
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

let frameA = null;
let frameB = null;
/** @type {{ el: HTMLIFrameElement, slide: number|null, ready: boolean }} */
let front = null;
/** @type {{ el: HTMLIFrameElement, slide: number|null, ready: boolean }} */
let back = null;

let index = 0;
/** Slide the user asked for; applied when the back buffer is ready. */
let pendingTarget = null;
let paused = false;
let deadline = Date.now() + SLIDE_MS;
let tickIv = null;
let navSerial = 0;
let loadTimer = null;
let navLockedUntil = 0;

function clampIndex(i) {
  const n = DEMOS.length;
  if (!n) return 0;
  return ((i % n) + n) % n;
}

function demoUrl(src) {
  return `${src}${src.includes('?') ? '&' : '?'}${CACHE_TAG}`;
}

function setLoading(on) {
  if (!loadingEl) return;
  loadingEl.classList.toggle('hidden', !on);
}

function clearLoadTimer() {
  if (loadTimer) {
    clearTimeout(loadTimer);
    loadTimer = null;
  }
}

function armLoadTimer(slide, serial) {
  clearLoadTimer();
  loadTimer = setTimeout(() => {
    if (serial !== navSerial) return;
    failNav(slide, 'timed out');
  }, LOAD_TIMEOUT_MS);
}

function failNav(slide, reason) {
  clearLoadTimer();
  pendingTarget = null;
  setLoading(false);
  const title = DEMOS[clampIndex(slide)]?.title ?? `slide ${slide}`;
  if (hud.hint) {
    hud.hint.textContent = `"${title}" failed to load (${reason}). Try Prev/Next or refresh the page.`;
  }
  renderDots();
}

function makeFrame(id, title) {
  const el = document.createElement('iframe');
  el.id = id;
  el.title = title;
  el.setAttribute('allow', 'accelerometer; autoplay; clipboard-write; encrypted-media; gyroscope; picture-in-picture');
  el.style.cssText =
    'position:absolute;inset:0;width:100%;height:100%;border:0;background:#000;opacity:0;pointer-events:none;z-index:1;';
  return { el, slide: null, ready: false };
}

function showFront() {
  front.el.style.opacity = '1';
  front.el.style.pointerEvents = 'auto';
  front.el.style.zIndex = '2';
  back.el.style.opacity = '0';
  back.el.style.pointerEvents = 'none';
  back.el.style.zIndex = '1';
}

function swapBuffers() {
  const tmp = front;
  front = back;
  back = tmp;
  showFront();
}

function resizeFrame(slot) {
  if (!slot?.el?.contentWindow || !viewport) return;
  try {
    const win = slot.el.contentWindow;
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
  resizeFrame(front);
}

function updateHudFor(i) {
  if (hud.title) hud.title.textContent = DEMOS[i]?.title ?? 'Demo';
  if (hud.hint && pendingTarget === null) {
    hud.hint.textContent =
      'Official example in iframe — drag to orbit. Sky, volumetric, and Jolt need WebGPU (Chrome/Edge).';
  }
  renderDots();
  updateTimer();
}

function renderDots() {
  if (!hud.dots) return;
  hud.dots.innerHTML = '';
  const activeDot = pendingTarget !== null ? pendingTarget : index;
  DEMOS.forEach((d, i) => {
    const b = document.createElement('button');
    b.type = 'button';
    b.className = 'dot' + (i === activeDot ? ' active' : '');
    b.title = d.title;
    b.setAttribute('aria-selected', i === activeDot ? 'true' : 'false');
    b.addEventListener('click', () => navigateTo(i));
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

function loadIntoBuffer(slot, slide, serial, { prefetch = false } = {}) {
  const target = clampIndex(slide);
  if (slot.slide === target && slot.ready) {
    if (!prefetch && pendingTarget === target) finishNav(target);
    return;
  }

  slot.slide = target;
  slot.ready = false;
  slot.el.removeAttribute('srcdoc');

  const onLoad = () => {
    slot.el.removeEventListener('load', onLoad);
    slot.el.removeEventListener('error', onError);
    clearLoadTimer();
    if (serial !== navSerial && !prefetch) return;
    if (slot.slide !== target) return;
    slot.ready = true;
    if (!prefetch && pendingTarget === target) finishNav(target);
  };

  const onError = () => {
    slot.el.removeEventListener('load', onLoad);
    slot.el.removeEventListener('error', onError);
    clearLoadTimer();
    slot.ready = false;
    if (!prefetch) failNav(target, 'load error');
  };

  slot.el.addEventListener('load', onLoad);
  slot.el.addEventListener('error', onError);
  if (!prefetch) armLoadTimer(target, serial);
  slot.el.src = demoUrl(DEMOS[target].src);
}

function finishNav(target) {
  target = clampIndex(target);
  if (back.slide !== target || !back.ready) return;

  swapBuffers();
  index = front.slide ?? target;
  pendingTarget = null;
  navLockedUntil = Date.now() + NAV_DEBOUNCE_MS;
  clearLoadTimer();
  setLoading(false);
  updateHudFor(index);
  setTimeout(resizeActive, 50);
  setTimeout(resizeActive, 400);
  prefetchAhead(index + 1);
}

function prefetchAhead(nextSlide) {
  const ahead = clampIndex(nextSlide);
  if (back.slide === ahead && back.ready) return;
  if (back.slide === ahead && !back.ready) return;
  const serial = navSerial;
  loadIntoBuffer(back, ahead, serial, { prefetch: true });
}

function navigateTo(i) {
  if (!DEMOS.length || !front || !back) return;
  const target = clampIndex(i);
  if (target === index && pendingTarget === null) return;

  deadline = Date.now() + SLIDE_MS;
  pendingTarget = target;
  if (hud.title) hud.title.textContent = DEMOS[target].title;
  renderDots();
  updateTimer();
  setLoading(true);

  if (back.slide === target && back.ready) {
    finishNav(target);
    return;
  }

  if (back.slide === target && !back.ready) {
    const serial = navSerial;
    armLoadTimer(target, serial);
    return;
  }

  navSerial += 1;
  const serial = navSerial;
  loadIntoBuffer(back, target, serial, { prefetch: false });
}

function startTicker() {
  clearInterval(tickIv);
  tickIv = setInterval(() => {
    updateTimer();
    if (!paused && Date.now() >= deadline) navigateTo(index + 1);
  }, 1000);
}

function initFrames() {
  if (!viewport) return;
  const existing = document.getElementById('demo-iframe');
  frameA = existing
    ? { el: existing, slide: null, ready: false }
    : makeFrame('demo-iframe', 'three.js official examples');
  if (!existing) viewport.appendChild(frameA.el);

  frameB = makeFrame('demo-iframe-preload', 'Demo preload');
  frameB.el.setAttribute('aria-hidden', 'true');
  viewport.appendChild(frameB.el);

  front = frameA;
  back = frameB;
  showFront();

  new ResizeObserver(() => resizeActive()).observe(viewport);
}

function boot() {
  initFrames();
  if (!DEMOS.length) return;

  hud.next?.addEventListener('click', () => {
    if (Date.now() < navLockedUntil) return;
    navigateTo(index + 1);
  });
  hud.prev?.addEventListener('click', () => {
    if (Date.now() < navLockedUntil) return;
    navigateTo(index - 1);
  });
  hud.pause?.addEventListener('click', () => {
    paused = !paused;
    if (hud.pause) hud.pause.textContent = paused ? 'Play' : 'Pause';
    if (!paused) deadline = Date.now() + Math.max(5000, deadline - Date.now());
    updateTimer();
  });

  index = 0;
  pendingTarget = 0;
  navSerial += 1;
  const serial = navSerial;
  setLoading(true);
  front.slide = 0;
  front.ready = false;
  front.el.removeAttribute('srcdoc');
  const onFirstLoad = () => {
    front.el.removeEventListener('load', onFirstLoad);
    front.el.removeEventListener('error', onFirstError);
    clearLoadTimer();
    front.ready = true;
    index = 0;
    pendingTarget = null;
    setLoading(false);
    updateHudFor(0);
    setTimeout(resizeActive, 50);
    setTimeout(resizeActive, 400);
    prefetchAhead(1);
  };
  const onFirstError = () => {
    front.el.removeEventListener('load', onFirstLoad);
    front.el.removeEventListener('error', onFirstError);
    failNav(0, 'load error');
  };
  front.el.addEventListener('load', onFirstLoad);
  front.el.addEventListener('error', onFirstError);
  armLoadTimer(0, serial);
  front.el.src = demoUrl(DEMOS[0].src);

  startTicker();
}

boot();