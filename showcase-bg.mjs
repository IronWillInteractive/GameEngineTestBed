/**
 * Iron Will viewport slideshow — jsDelivr import map (three@0.171.0).
 */
if (globalThis.__IWI_SHOWCASE_BG__) {
  /* already running */
} else {
globalThis.__IWI_SHOWCASE_BG__ = true;

const XBOT =
  'https://cdn.jsdelivr.net/gh/mrdoob/three.js@r170/examples/models/gltf/Xbot.glb';
const SLIDE_MS = 100_000;

const viewport = document.getElementById('demo-viewport-frame');
const mount = document.getElementById('bg-mount');
const loadingEl = document.getElementById('demo-loading');

const hud = {
  title: document.getElementById('demo-title'),
  timer: document.getElementById('demo-timer'),
  hint: document.getElementById('demo-hint'),
  dots: document.getElementById('demo-dots'),
  btnPrev: document.getElementById('demo-prev'),
  btnNext: document.getElementById('demo-next'),
  btnPause: document.getElementById('demo-pause'),
};

const failedIds = new Set();
let webgpuOk = false;
let webgpuModulesOk = false;

function setLoading(on, text) {
  if (!loadingEl) return;
  loadingEl.textContent = text || 'Loading…';
  loadingEl.classList.toggle('hidden', !on);
}

function getViewportSize() {
  const el = viewport || mount?.parentElement;
  return {
    w: Math.max(1, el?.clientWidth || 640),
    h: Math.max(1, el?.clientHeight || 360),
  };
}

function viewportAspect() {
  const { w, h } = getViewportSize();
  return w / h;
}

async function probeWebGPU() {
  try {
    if (!navigator.gpu) return false;
    return !!(await navigator.gpu.requestAdapter());
  } catch {
    return false;
  }
}

async function probeWebGPUModules() {
  try {
    await import('three/webgpu');
    await import('three/addons/physics/JoltPhysics.js');
    return true;
  } catch (e) {
    console.warn('WebGPU modules unavailable', e);
    return false;
  }
}

async function preloadWebGL() {
  await Promise.all([
    import('three'),
    import('three/addons/controls/OrbitControls.js'),
    import('three/addons/objects/Sky.js'),
    import('three/addons/loaders/GLTFLoader.js'),
  ]);
}

function fitRenderer(renderer, camera) {
  const { w, h } = getViewportSize();
  renderer.setSize(w, h, true);
  if (camera) {
    camera.aspect = w / h;
    camera.updateProjectionMatrix();
  }
}

function bindResize(renderer, camera) {
  let t;
  const onResize = () => {
    clearTimeout(t);
    t = setTimeout(() => fitRenderer(renderer, camera), 80);
  };
  onResize();
  const ro = viewport ? new ResizeObserver(onResize) : null;
  ro?.observe(viewport);
  window.addEventListener('resize', onResize);
  return () => {
    clearTimeout(t);
    ro?.disconnect();
    window.removeEventListener('resize', onResize);
  };
}

function makeRenderer(THREE) {
  const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: false });
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
  renderer.setClearColor(0x0a0c10, 1);
  fitRenderer(renderer, null);
  return renderer;
}

async function createSkyDemo() {
  const THREE = await import('three');
  const { OrbitControls } = await import('three/addons/controls/OrbitControls.js');
  const { Sky } = await import('three/addons/objects/Sky.js');

  const scene = new THREE.Scene();
  const camera = new THREE.PerspectiveCamera(55, viewportAspect(), 0.1, 5000);
  camera.position.set(0, 8, 24);

  const sky = new Sky();
  sky.scale.setScalar(450000);
  scene.add(sky);

  const uniforms = sky.material.uniforms;
  const sun = new THREE.Vector3();
  let azimuth = 18;

  const knot = new THREE.Mesh(
    new THREE.TorusKnotGeometry(1.1, 0.32, 128, 20),
    new THREE.MeshStandardMaterial({ color: 0xadb8c8, metalness: 0.65, roughness: 0.35 })
  );
  knot.position.set(0, 2, 0);
  scene.add(knot);
  scene.add(new THREE.HemisphereLight(0xffffff, 0x334455, 0.35));
  const dir = new THREE.DirectionalLight(0xfff4e6, 1.1);
  dir.position.set(8, 12, 6);
  scene.add(dir);

  const applySky = () => {
    uniforms.turbidity.value = 8;
    uniforms.rayleigh.value = 2.2;
    uniforms.mieCoefficient.value = 0.005;
    uniforms.mieDirectionalG.value = 0.7;
    uniforms.cloudCoverage.value = 0.42;
    uniforms.cloudDensity.value = 0.38;
    uniforms.cloudElevation.value = 0.48;
    uniforms.showSunDisc.value = true;
    sun.setFromSphericalCoords(
      1,
      THREE.MathUtils.degToRad(32),
      THREE.MathUtils.degToRad(azimuth)
    );
    uniforms.sunPosition.value.copy(sun);
  };
  applySky();

  const renderer = makeRenderer(THREE);
  renderer.toneMapping = THREE.ACESFilmicToneMapping;
  renderer.toneMappingExposure = 0.42;
  fitRenderer(renderer, camera);

  const controls = new OrbitControls(camera, renderer.domElement);
  controls.enablePan = false;
  controls.target.set(0, 2, 0);
  controls.minDistance = 6;
  controls.maxDistance = 120;

  const offResize = bindResize(renderer, camera);
  let raf;
  let running = true;

  const tick = () => {
    if (!running) return;
    raf = requestAnimationFrame(tick);
    azimuth += 0.015;
    applySky();
    uniforms.time.value = performance.now() * 0.001;
    knot.rotation.y += 0.004;
    controls.update();
    renderer.render(scene, camera);
  };
  tick();

  return {
    canvas: renderer.domElement,
    dispose() {
      running = false;
      cancelAnimationFrame(raf);
      offResize();
      controls.dispose();
      renderer.dispose();
    },
  };
}

async function createKnotDemo() {
  const THREE = await import('three');
  const { OrbitControls } = await import('three/addons/controls/OrbitControls.js');

  const scene = new THREE.Scene();
  scene.background = new THREE.Color(0x121820);
  const camera = new THREE.PerspectiveCamera(50, viewportAspect(), 0.1, 200);
  camera.position.set(4, 3, 6);

  scene.add(new THREE.GridHelper(20, 20, 0x4db8ff, 0x2a3544));
  const knot = new THREE.Mesh(
    new THREE.TorusKnotGeometry(1, 0.34, 200, 32),
    new THREE.MeshStandardMaterial({ color: 0xe07a3a, metalness: 0.5, roughness: 0.25 })
  );
  knot.position.y = 1.2;
  scene.add(knot);
  scene.add(new THREE.AmbientLight(0xffffff, 0.4));
  const key = new THREE.DirectionalLight(0xffffff, 1.3);
  key.position.set(4, 8, 6);
  scene.add(key);

  const renderer = makeRenderer(THREE);
  fitRenderer(renderer, camera);
  const controls = new OrbitControls(camera, renderer.domElement);
  controls.target.set(0, 1.2, 0);

  const offResize = bindResize(renderer, camera);
  let raf;
  let running = true;
  const tick = () => {
    if (!running) return;
    raf = requestAnimationFrame(tick);
    knot.rotation.y += 0.012;
    controls.update();
    renderer.render(scene, camera);
  };
  tick();

  return {
    canvas: renderer.domElement,
    dispose() {
      running = false;
      cancelAnimationFrame(raf);
      offResize();
      controls.dispose();
      renderer.dispose();
    },
  };
}

async function createSkinningDemo() {
  const THREE = await import('three');
  const { OrbitControls } = await import('three/addons/controls/OrbitControls.js');
  const { GLTFLoader } = await import('three/addons/loaders/GLTFLoader.js');

  const scene = new THREE.Scene();
  scene.background = new THREE.Color(0x1a2030);
  const camera = new THREE.PerspectiveCamera(45, viewportAspect(), 1, 100);
  camera.position.set(-1.2, 2, 3.5);

  scene.add(new THREE.HemisphereLight(0xffffff, 0x3d4555, 2));
  const dir = new THREE.DirectionalLight(0xffffff, 2.2);
  dir.position.set(3, 10, 10);
  scene.add(dir);

  const ground = new THREE.Mesh(
    new THREE.PlaneGeometry(80, 80),
    new THREE.MeshPhongMaterial({ color: 0x3a4250 })
  );
  ground.rotation.x = -Math.PI / 2;
  scene.add(ground);

  const renderer = makeRenderer(THREE);
  fitRenderer(renderer, camera);
  const controls = new OrbitControls(camera, renderer.domElement);
  controls.target.set(0, 1, 0);

  const timer = new THREE.Timer();
  const baseActions = {};
  let mixer;
  let current = 'idle';
  const sequence = ['idle', 'walk', 'run'];
  let seqIdx = 0;
  let seqTimer = 0;

  await new Promise((resolve, reject) => {
    new GLTFLoader().load(XBOT, (gltf) => {
      scene.add(gltf.scene);
      mixer = new THREE.AnimationMixer(gltf.scene);
      for (const clip of gltf.animations) {
        if (!sequence.includes(clip.name)) continue;
        const action = mixer.clipAction(clip);
        action.setEffectiveWeight(clip.name === 'idle' ? 1 : 0);
        action.play();
        baseActions[clip.name] = action;
      }
      resolve();
    }, undefined, reject);
  });

  const crossTo = (name) => {
    if (!baseActions[name] || name === current) return;
    const from = baseActions[current];
    const to = baseActions[name];
    if (from) from.crossFadeTo(to, 0.35, true);
    to.setEffectiveWeight(1);
    current = name;
  };

  const offResize = bindResize(renderer, camera);
  let raf;
  let running = true;
  const onKey = (e) => {
    if (e.key === '1') crossTo('idle');
    if (e.key === '2') crossTo('walk');
    if (e.key === '3') crossTo('run');
  };
  mount.addEventListener('keydown', onKey);

  const tick = () => {
    if (!running) return;
    raf = requestAnimationFrame(tick);
    timer.update();
    const dt = timer.getDelta();
    seqTimer += dt;
    if (seqTimer > 8) {
      seqTimer = 0;
      seqIdx = (seqIdx + 1) % sequence.length;
      crossTo(sequence[seqIdx]);
    }
    mixer.update(dt);
    controls.update();
    renderer.render(scene, camera);
  };
  tick();

  return {
    canvas: renderer.domElement,
    dispose() {
      running = false;
      cancelAnimationFrame(raf);
      mount.removeEventListener('keydown', onKey);
      offResize();
      controls.dispose();
      renderer.dispose();
    },
  };
}

async function createJoltDemo() {
  const THREE = await import('three/webgpu');
  const { OrbitControls } = await import('three/addons/controls/OrbitControls.js');
  const { JoltPhysics } = await import('three/addons/physics/JoltPhysics.js');

  const physics = await JoltPhysics();
  const position = new THREE.Vector3();
  const scene = new THREE.Scene();
  scene.background = new THREE.Color(0x2a3038);

  const camera = new THREE.PerspectiveCamera(50, viewportAspect(), 0.1, 100);
  camera.position.set(-1, 1.5, 2);
  camera.lookAt(0, 0.5, 0);

  scene.add(new THREE.HemisphereLight(0xffffff, 0x444444, 1.1));
  const dir = new THREE.DirectionalLight(0xffffff, 2.2);
  dir.position.set(5, 5, 5);
  dir.castShadow = true;
  scene.add(dir);

  const floor = new THREE.Mesh(
    new THREE.BoxGeometry(10, 5, 10),
    new THREE.MeshBasicMaterial()
  );
  floor.position.y = -2.5;
  floor.userData.physics = { mass: 0 };
  floor.visible = false;
  scene.add(floor);

  const mat = new THREE.MeshLambertMaterial();
  const matrix = new THREE.Matrix4();
  const boxes = new THREE.InstancedMesh(new THREE.BoxGeometry(0.08, 0.08, 0.08), mat, 200);
  boxes.instanceMatrix.setUsage(THREE.DynamicDrawUsage);
  boxes.userData.physics = { mass: 1 };
  scene.add(boxes);
  for (let i = 0; i < boxes.count; i++) {
    matrix.setPosition(Math.random() - 0.5, Math.random() * 2, Math.random() - 0.5);
    boxes.setMatrixAt(i, matrix);
  }
  physics.addScene(scene);

  const renderer = new THREE.WebGPURenderer({ antialias: true });
  await renderer.init();
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
  renderer.setClearColor(0x2a3038, 1);
  fitRenderer(renderer, camera);

  const controls = new OrbitControls(camera, renderer.domElement);
  controls.target.y = 0.5;

  const tossIv = setInterval(() => {
    const idx = Math.floor(Math.random() * boxes.count);
    position.set(0, Math.random() + 2, 0);
    physics.setMeshPosition(boxes, position, idx);
  }, 400);

  const offResize = bindResize(renderer, camera);
  let running = true;
  renderer.setAnimationLoop(() => {
    if (running) renderer.render(scene, camera);
  });

  return {
    canvas: renderer.domElement,
    dispose() {
      running = false;
      clearInterval(tossIv);
      renderer.setAnimationLoop(null);
      offResize();
      controls.dispose();
      renderer.dispose();
    },
  };
}

const slideDefs = [
  { id: 'sky', title: 'Procedural sky', hint: 'Drag to orbit — WebGL via jsDelivr three@0.171.0', needsWebGPU: false, create: createSkyDemo },
  { id: 'knot', title: 'Grid + knot', hint: 'Stable baseline scene.', needsWebGPU: false, create: createKnotDemo },
  { id: 'skinning', title: 'Character (Xbot)', hint: 'Keys 1/2/3 after clicking the frame.', needsWebGPU: false, create: createSkinningDemo },
  { id: 'jolt', title: 'Jolt physics', hint: 'WebGPU only — skipped if load fails.', needsWebGPU: true, create: createJoltDemo },
];

let slides = [];
let index = 0;
let activeDemo = null;
let slideDeadline = Date.now() + SLIDE_MS;
let paused = false;
let tickIv;
let switching = false;

function rebuildSlides() {
  slides = slideDefs.filter(
    (d) => !failedIds.has(d.id) && (!d.needsWebGPU || (webgpuOk && webgpuModulesOk))
  );
  if (!slides.length) {
    slides = slideDefs.filter((d) => d.id === 'knot' || d.id === 'sky');
  }
  if (index >= slides.length) index = 0;
}

function renderDots() {
  if (!hud.dots) return;
  hud.dots.innerHTML = '';
  slides.forEach((s, i) => {
    const b = document.createElement('button');
    b.type = 'button';
    b.className = 'dot' + (i === index ? ' active' : '');
    b.title = s.title;
    b.addEventListener('click', () => goTo(i));
    hud.dots.appendChild(b);
  });
}

function updateTimer() {
  if (!hud.timer) return;
  const left = Math.max(0, slideDeadline - Date.now());
  const sec = Math.ceil(left / 1000);
  hud.timer.textContent = paused ? 'paused' : `${Math.floor(sec / 60)}:${String(sec % 60).padStart(2, '0')}`;
}

async function mountSlide(i) {
  const def = slides[i];
  if (!def) return;

  hud.title && (hud.title.textContent = def.title);
  hud.hint && (hud.hint.textContent = def.hint);
  renderDots();

  setLoading(true, `Loading ${def.title}…`);
  let nextDemo;
  try {
    nextDemo = await def.create();
  } catch (err) {
    console.warn('Slide load failed:', def.id, err);
    failedIds.add(def.id);
    rebuildSlides();
    setLoading(false);
    if (hud.hint) {
      hud.hint.textContent = `Skipped “${def.title}” (${err?.message || 'load error'}).`;
    }
    if (slides.length && slides.some((s) => s.id !== def.id)) {
      const j = slides.findIndex((s) => s.id !== def.id);
      await loadSlideAt(j >= 0 ? j : 0);
    }
    return;
  }

  const oldCanvas = mount.querySelector('canvas');
  if (nextDemo.canvas) {
    if (!mount.contains(nextDemo.canvas)) mount.appendChild(nextDemo.canvas);
    if (oldCanvas && oldCanvas !== nextDemo.canvas) oldCanvas.remove();
  }

  activeDemo?.dispose();
  activeDemo = nextDemo;

  setLoading(false);
  slideDeadline = Date.now() + SLIDE_MS;
  updateTimer();
  mount.focus({ preventScroll: true });
}

async function loadSlideAt(i) {
  if (!slides.length) return;
  index = ((i % slides.length) + slides.length) % slides.length;
  await mountSlide(index);
}

async function goTo(i) {
  if (switching || !slides.length) return;
  switching = true;
  try {
    await loadSlideAt(i);
  } finally {
    switching = false;
  }
}

function startTicker() {
  clearInterval(tickIv);
  tickIv = setInterval(() => {
    updateTimer();
    if (!paused && Date.now() >= slideDeadline) goTo(index + 1);
  }, 1000);
}

async function init() {
  if (!mount || !viewport) return;

  setLoading(true, 'Loading three.js…');
  try {
    await preloadWebGL();
  } catch (err) {
    console.error(err);
    setLoading(false);
    if (hud.hint) hud.hint.textContent = 'Could not load three.js from jsDelivr. Check network / adblock.';
    return;
  }

  webgpuOk = await probeWebGPU();
  if (webgpuOk) webgpuModulesOk = await probeWebGPUModules();
  rebuildSlides();
  setLoading(false);

  hud.btnNext?.addEventListener('click', () => goTo(index + 1));
  hud.btnPrev?.addEventListener('click', () => goTo(index - 1));
  hud.btnPause?.addEventListener('click', () => {
    paused = !paused;
    hud.btnPause && (hud.btnPause.textContent = paused ? 'Play' : 'Pause');
    if (!paused) slideDeadline = Date.now() + Math.max(8000, slideDeadline - Date.now());
    updateTimer();
  });
  mount.addEventListener('pointerdown', () => mount.focus({ preventScroll: true }));

  await goTo(0);
  startTicker();
}

init();
}