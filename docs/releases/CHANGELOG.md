# Changelog

**Iron Will Interactive — Game Engine Test Bed** (C++, bgfx, GLFW).  
**Organization:** [Iron Will Interactive](https://gamedev44.github.io/IronWill/)  
Early local git commits may still show the legacy committer name `PGD-Development` on existing SHAs until history is rewritten.

Format: [Keep a Changelog](https://keepachangelog.com/) + project metrics and step-by-step breakdown.

---

## [Unreleased] — modular layout + repo docs (2026-12-06)

**Credits (this batch):** GameDev44 — unless noted, each step below.

### Engine structure — `core/` + `modules/` (GameDev44)

1. **GameDev44:** Split `Engine/project-root` into `core/engine/` (platform + shared core headers) and `modules/engine/` (render, physics, editor, assets, blueprint).
2. **GameDev44:** Added `core/CMakeLists.txt` (`engine_platform`, `engine_core` interface includes) and moved module libs to `modules/CMakeLists.txt`.
3. **GameDev44:** Kept intentional CMake links — assets→blueprint, render→assets, editor→platform+render, physics→blueprint; physics still does not link render.
4. **GameDev44:** Preserved `#include <engine/...>` by using dual include roots (`core` + `modules`).
5. **GameDev44:** Pointed viewer shader path at `modules/engine/render/shaders/`.
6. **GameDev44:** Removed the flat `engine/` tree at project-root (sources now only under `core/` and `modules/`).

### Documentation (GameDev44)

7. **GameDev44:** Added `docs/guides/MODULAR-ARCHITECTURE.md` (core vs modules, targets, coupling rules).
8. **GameDev44:** Updated root `README.md` — native layout section, Mermaid labels, docs table link.
9. **GameDev44:** Updated `docs/README.md` and `Engine/project-root/README.md` layout blurb.

### Verification (GameDev44)

10. **GameDev44:** Full `setup-engine.ps1 -Viewer -Reconfigure` on a fresh `.env` — vcpkg manifest install (~3 min) + Jolt FetchContent configure, then Release `engine_viewer` linked clean from `core/` + `modules/`.
11. **GameDev44:** Captured post-build viewer proof `Engine/project-root/screenshots/engine_viewer_20261206-162102.png`.

### Web showcase slideshow (`showcase/showcase-iframe.mjs`) (GameDev44)

12. **GameDev44:** Rewrote iframe double-buffer navigation — front/back slots track slide index + ready state; removed the bad `index === preloadIndex` swap that could blank the first slide on GitHub Pages.
13. **GameDev44:** Bounded slide indices to `DEMOS.length`; clamped prev/next/dot jumps; short nav debounce so rapid clicks cannot stack conflicting pending targets.
14. **GameDev44:** Added 45s load timeout and load/error handlers so a failed demo cannot stall the state machine silently.
15. **GameDev44:** Show loading overlay during transitions; resize active iframe after swap so the viewport matches the visible demo.
16. **GameDev44:** Dropped duplicate initial `src` on `#demo-iframe` in `index.html` (loader script owns first paint); bumped `showcase-iframe.mjs` cache bust `v=12` / demo query `v=184`.
17. **GameDev44:** `demos/sky.html` — lil-gui stays visible inside the iframe (`z-index` on GUI root; no hide-when-embedded).

### GitHub source link (GameDev44)

18. **GameDev44:** Replaced the small top-right icon with a fixed bottom-right **View source code on GitHub** bar + large Octicon hit target (`site-github-fab`), styled to match site chrome without covering demo controls (`z-index` above overlays, safe-area padding).

### Per-demo viewport controls (GameDev44)

19. **GameDev44:** Added `demos/css/viewport-chrome.css` — in-iframe viewport root, hint bar, and z-index for lil-gui / Stats inside each demo.
20. **GameDev44:** `demos/sky.html` — viewport shell + hint for orbit and lil-gui panels (atmosphere, sun, clouds); canvas mounted under `#demo-viewport-root`.
21. **GameDev44:** `demos/skinning.html` — viewport shell + hint documenting lil-gui animation controls and FPS (no new global UI).
22. **GameDev44:** `demos/volumetric.html` — viewport shell + hint for OrbitControls only (orbit + scroll zoom); no GUI added (demo has none).
23. **GameDev44:** `demos/jolt.html` — viewport shell + hint for orbit, zoom, and FPS; Stats kept inside the demo viewport.
24. **GameDev44:** Bumped slideshow demo cache tag to `v=185` in `showcase/showcase-iframe.mjs`.

### GitHub Pages homepage (`index.html`) (GameDev44)

25. **GameDev44:** Redesigned the showcase homepage as a UNIGINE-style docs layout — fixed developer header, left sidebar TOC with filter, and main-column section rows with thumbnails.
26. **GameDev44:** Kept dark/white palette with selective orange accents (title rule, live-demo band, active TOC, one key metric) instead of the earlier orange-heavy hero.
27. **GameDev44:** Added `docs/design/homepage-concepts.html` for A/B/C direction review before locking the hybrid look.
28. **GameDev44:** Refreshed the site brand block — **Iron Will Developer / Game Engine Test Bed** plus subtitle *A C++ game engine with live WebGPU demos.*
29. **GameDev44:** Expanded the live viewport (larger `16:9` frame, fullscreen on `#demo-stage`) and moved slideshow **Prev / Pause / Next / dots** into a bar **below** the iframe so only the main frame stays interactive.
30. **GameDev44:** Added optional **Cash App** donate control in the header (`$4sterCash`) and a bottom-right **View source code on GitHub** FAB.
31. **GameDev44:** Sidebar search with suggestion dropdown; TOC scroll-spy and filter; prominent **Overview** lead link above **Getting started**.
32. **GameDev44:** New **Overview** section (README summary, modules, features, **View full README**); reordered content — landing → doc cards → live viewport → overview → getting started.
33. **GameDev44:** Doc-index **Live viewport** card uses static `docs/design/section-thumb-live-viewport.png` (sky demo capture) instead of cloning the live iframe for thumbnails.
34. **GameDev44:** Full-width docs main column, homepage zoom guard for embedded previews, and section reorder (`#setup` before metrics tail).
35. **GameDev44:** Added styled legal pages (`docs/legal/*.html`, `legal.css`, `legal-raw-link.js`) with in-page policy text and GitHub markdown source links; added `docs/legal/PRIVACY.md`.
36. **GameDev44:** Reordered sidebar TOC to match on-page section order and removed duplicate **Rebuild** link to `#setup`.

---

## Project metrics (snapshot 2026-12-06)

### Git history

| Metric | Value |
|--------|------:|
| Commits on `main` | 2 |
| Commits all branches (incl. WIP) | 5 |
| Organization | Iron Will Interactive |
| Git committer label (legacy on SHAs) | `PGD-Development` (5) — former name, not current brand |
| First commit | 2026-11-29 `096b155` |
| Latest `main` | 2026-12-06 `8907ead` |
| Diff `096b155` → `8907ead` | 1,576 files touched, +634,663 / −13 lines (mostly viewer + offline UI sources + shaders) |
| Uncommitted session (est.) | 16 files, +578 / −219 lines on top of `8907ead` |

### Source tree (`Engine/project-root`, excl. `.env/`, `node_modules`)

| Category | Count |
|----------|------:|
| **Total tracked source files** (`.cpp`, `.hpp`, `.h`, `.sc`, `.lua`, `.ps1`, `.bat`) | 52 |
| **C++ translation units** (`.cpp`) | 20 |
| **C++ headers** (`.hpp`) | 15 |
| **C headers** (`.h`) | 2 |
| **bgfx shaders** (`.sc`) | 10 |
| **PowerShell** (`.ps1`) | 3 |
| **Batch** (`.bat`) | 1 |
| **Lua** (`.lua`) | 1 |
| **CMake lists** | 4 |
| **Documentation** (`.md`, excl. internal planning) | 11 files, ~444 lines |

### Lines of code (physical lines, same exclusions)

| Language / type | Files | Lines (approx.) |
|-----------------|------:|------------------:|
| C++ (`.cpp`) | 20 | 5,771 |
| C++ headers (`.hpp`) | 15 | 544 |
| C headers (`.h`) | 2 | 166 |
| Shader (`.sc`) | 10 | 70 |
| PowerShell | 3 | 264 |
| Batch | 1 | 25 |
| Lua | 1 | 11 |
| **Subtotal engine tree** | **52** | **~6,851** |

### C++ module footprint (`.cpp` / `.hpp` / `.h` only)

| Module | Lines (approx.) | Role |
|--------|----------------:|------|
| `engine/editor/` (active files at folder root) | 1,288 | Camera, gizmo, toolbar, module, grid, ray pick |
| `engine/editor/ui/` (not in v1 link line) | 2,931 | ImGui shell experiment |
| `engine/render/` | 617 | bgfx mesh, lines, textures |
| `engine/platform/` | 331 | GLFW window, input, wheel hook |
| `engine/assets/` | 533 | GLTF mesh + blueprint glue |
| `engine/blueprint/` | 78 | Vehicle blueprint sample |
| `apps/viewer/` | 211 | `engine_viewer` entry |
| `apps/test_flight/` | (in 20 cpp total) | Flight test app |

### Key file sizes (active editor — lines)

| File | Lines |
|------|------:|
| `TransformGizmo.cpp` | 331 |
| `EditorViewportCamera.cpp` | 251 |
| `EditorModule.cpp` | 202 |
| `ViewerToolbar.cpp` | 131 |
| `ViewportRay.cpp` | 78 |
| `EditorSceneGrid.cpp` | 44 |

### Languages in repo (engineering)

| Language | Use |
|----------|-----|
| **C++17** | Engine, viewer, editor |
| **bgfx shader language** (`.sc`) | Mesh, color, wire, imgui (offline) |
| **PowerShell** | Setup, capture, launch |
| **CMake** | Build + vcpkg manifest |
| **Lua** | Blueprint scripting hook |
| **Markdown** | Docs, license, changelog |
| **JSON** | `vcpkg.json`, workspace configs (local, gitignored) |

### v1 showcase — work item tally (manual count)

| Area | Steps completed |
|------|----------------:|
| Viewer / render stability | 12 |
| Input / camera / fly | 14 |
| Gizmo / transform | 11 |
| UI overlay (ViewerToolbar) | 8 |
| Scene / grid / placement | 6 |
| Build / setup / gitignore | 10 |
| Docs / legal / release | 9 |
| Repo hygiene / GitHub prep | 7 |
| **Total discrete tasks** | **~77** |

---

## [1.0.0-showcase] — 2026-12-06

**Theme:** First public showcase build — runnable exe + full source, not production game runtime.

### Floor grid & character placement (6 steps)

1. Added `EditorSceneGrid.hpp/.cpp` — XZ grid, major/minor spacing, axis accent lines.
2. Hooked grid draw in `main.cpp` before mesh pass (`drawGizmoLines`).
3. Extended `meshWorldBounds()` to output min/max for planting.
4. Computed `plantOnGrid` offset so bind-pose feet sit on **Y = 0**.
5. Set orbit focus to torso height at world origin after plant.
6. Registered `EditorSceneGrid.cpp` in `engine/CMakeLists.txt`.

### ViewerToolbar polish (8 steps)

1. Resized panel padding and button geometry (`kButtonW/H`, title strip).
2. Added `appendOutline()` for panel and button borders.
3. Per-button hover states (`hoverBase_`, `hoverWire_`) without changing hit logic.
4. Separated fly-speed strip (read-only display).
5. Tuned `dbgText` columns/attributes (`IRON WILL VIEWER` header).
6. Aligned debug text rows to new layout (cols 3–8).
7. Kept `pointerOverUi_` on toggles only — wheel still updates speed over chrome.
8. Window title via `EditorModule` — `fly %.1f u/s` suffix.

### Gizmo & modes (11 steps)

1. Remapped modes: **G** translate, **R** rotate, **S** scale (not while RMB fly).
2. Built rotation ring geometry (32 segments × 3 axes) in `buildLineGeometry()`.
3. Ring picking via ray vs tessellated circle segments.
4. Screen-space ring drag (`atan2` in NDC) for rotate mode.
5. Translate/scale axis drag unchanged (screen-axis delta).
6. Undo stacks in `EditorModule` (`TransformSnapshot` push on drag end).
7. Ctrl+Z / Ctrl+Y / Ctrl+Shift+Z wiring in `update()`.
8. G/R/S edge detection in shortcut loop when editor active.
9. W/E/R old map removed from shortcuts.
10. Help text updated in `printHelp()`.
11. Snap + shift boost on gizmo preserved.

### Fly camera & input (14 steps)

1. Win32 `WM_MOUSEWHEEL` subclass on GLFW HWND.
2. `g_activeWindow` + `ensureWheelHook()` in `pollEvents()`.
3. Scroll applies ±0.5 `flyMoveSpeed` when editor on (incl. RMB fly).
4. Removed `!rmb` gate that blocked wheel while flying.
5. Removed mistaken reliance on `glfwSetWindowUserPointer` for scroll after bgfx init.
6. Shift/Ctrl fly boost only with RMB + W/S.
7. RMB look + WASD in `updateFreecamMove()`.
8. MMB pan orbit/fly paths kept.
9. `` ` `` toggle editor; Shift+F1 freecam.
10. Orbit damping + distance scroll when editor off.
11. `blockCameraInput` when toolbar UI blocks.
12. Gizmo drag blocks camera.
13. Title bar live speed update each frame.
14. Toolbar + title show same `flyMoveSpeed`.

### Build, setup, repo (10 steps)

1. Rewrote `setup-all.ps1` — Doctor, winget deps, vcpkg clone/bootstrap.
2. Added `-Viewer`, `-Reconfigure`, removed auto `git init` on setup.
3. `setup-engine.ps1` + `setup-engine.bat` at SD root.
4. `FIRST-TIME-SETUP.md` for newcomers.
5. SD root cleanup — move-only to `MISC_before_delete\` + `MANIFEST.md`.
6. `docs/planning`, `.cursor`, `.vscode`, workspaces gitignored.
7. Root `.gitignore` + engine `.gitignore` expanded.
8. `README.md` (SD + engine) refresh.
9. `DISTRIBUTION.md` portable folder list.
10. `THIRD_PARTY.md` + license draft under `docs/legal/`.

### Docs & release (9 steps)

1. First-person header comments on `main.cpp`, `EditorModule`, `EditorViewportCamera`, `Window`, etc.
2. `RELEASE-v1.md` scope statement.
3. This `CHANGELOG.md` (metrics + history).
4. `docs/README.md` index.
5. Quarantined `AgentDebugLog.hpp` (diagnostics only).
6. Scrubbed public docs referencing local-only IDE paths.
7. Changelog and credits under Iron Will Interactive.
8. GameEngineTestBed GitHub remote prepared locally.
9. Rebuild path documented so gitignored `.env` is one script away.

---

## [0.3.0] — 2026-12-06 · `8907ead`

**Restore pre-ImGui viewer: ViewerToolbar overlay and backbuffer rendering.**

### Steps (12)

1. Reverted active link to ImGui / docking shell on `main`.
2. Restored `ViewerToolbar` update/draw path in `EditorModule`.
3. Single backbuffer `beginScene` / `endFrame` order.
4. `drawMesh` + gizmo lines + overlay submit order fixed.
5. Wireframe: `wireIbh` + `fs_wire.sc` line list path.
6. `toggleWireframe` / `toggleBaseColorMap` in toolbar.
7. `EditorViewportCamera` PZO-style fly + orbit.
8. `TransformGizmo` axis pick + translate drag.
9. CMake copy rules: shaders, GLB, base color PNG beside exe.
10. `Capture-EngineViewer.ps1` + screenshot dir.
11. `vcpkg.json` imgui feature removed from default viewer manifest.
12. Window title **Engine MVP - GLB viewer** for capture script.

---

## [0.2.0] — 2026-12-06 (branch only)

**`editor-ui-broken` @ `37dd75c` — 3 commits on branch; not merged to `main`.**

### Steps attempted (9)

1. Added ImGui + `glfw-binding` + `docking-experimental` vcpkg feature set (reference).
2. `EditorShell.cpp` — `DockSpaceOverViewport`, viewport panel.
3. `ImGuiBgfx.cpp` + `imgui_impl_glfw.cpp` integration.
4. Scene color RT (`beginSceneTarget` / `sceneColorTex_`).
5. ImGui `Image` sampling scene texture in viewport.
6. Secondary bgfx views (scene vs UI).
7. Deferred `DockBuilder` layout (frame ≥ 2 experiments).
8. Debug NDJSON logging to trace `bgfx::frame` crash.
9. Rolled back: fault with offscreen RT + ImGui on D3D11 — branch kept for reference.

---

## [0.1.0] — 2026-11-29 · `096b155`

**Initial project skeleton.**

### Steps (18)

1. Root `CMakeLists.txt` — C++17, options `ENGINE_SCRIPT_LUA` / `V8`.
2. `engine/CMakeLists.txt` — sublibs split.
3. `engine_platform` — GLFW window stub.
4. `engine_render` — bgfx init, mesh VB/IB, colored lines.
5. `engine_assets` — GLTF via cgltf.
6. `engine_editor` — camera stubs.
7. `engine_blueprint` — Lua vehicle blueprint sample.
8. `apps/viewer/main.cpp` — open window, load mesh, loop.
9. `apps/test_flight` target scaffold.
10. Shader sources `.sc` for mesh + color passes.
11. `vcpkg.json` — glfw3, glm, cgltf, bgfx.
12. `setup-all.ps1` first version — vcpkg clone, cmake configure.
13. `content/` tree for runtime exports.
14. `docs/handoff/README.md` — DCC → engine contract.
15. `docs/editor-ui.md` — native editor roadmap.
16. Jolt Physics FetchContent placeholder.
17. `.gitignore` for `.env/`.
18. Initial local git commit.

---

## Pre-git / content (not in commit metrics)

1. Sandbox character mesh **SKM_BASP_SandboxCharacter.glb** authored/imported for viewer.
2. **T_BASP_SandboxCharacter_BaseColor.png** paired texture.
3. SD **examples/** WebGL labs (caustics, glass, SDF, jello) for rendering R&D.
4. Unreal **PZO** kept as separate workspace reference (not in engine repo).

---

## Rebuild after clone

```powershell
.\setup-engine.ps1 -Viewer
```

Recreates gitignored `.env/vcpkg`, `build/`, and `engine_viewer.exe`. See `docs/guides/FIRST-TIME-SETUP.md`.

---

*Maintained by [Iron Will Interactive](https://gamedev44.github.io/IronWill/).*