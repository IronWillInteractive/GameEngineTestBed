# YOSE Engine — Editor UI (master notes)

C++ engine (**bgfx**), **Lua** + **JavaScript (V8)** scripting per project master plan. Native shell: **`editor/`** (ImGui + engine API). Browser labs are interim rendering reference only.

## Split UI by phase

| Phase | Surface | Role |
|-------|---------|------|
| **Now** | `engine_viewer` (GLFW) | GLB bind-pose preview; fly camera; no chrome |
| **Now (interim)** | `editor/babylon-lab/cdn/` (`01`–`05`, **`05-master.html`**) | Right **master debug panel** — SSAO/GI/SSR, sky, exposure, scenes; tune look before bgfx port |
| **Now (interim)** | `editor/lighting-lab-babylon/`, `editor/lighting-lab/` | Babylon Inspector (`I`); Three WebGPU reference |
| **Planned** | ImGui **editor shell** | Viewport, assets, inspectors; depends only on `engine/api` |
| **Month 4+** | **Animation timeline** | Notifies sidecar JSON (see `docs/handoff/README.md`) |
| **Month 5+** | Locomotion / pose search UI | Tied to `engine/animation/locomotion` |

Lighting/browser UI does **not** replace the native editor. Settings from the Babylon master panel are the contract to port into bgfx passes.

## Decision: script editor = embedded Monaco (not VS Code)

**Status:** decided  
**Date:** 2025-12-06

### Chosen

- Embed **[Monaco](https://github.com/microsoft/monaco-editor)** (VS Code’s editor component) inside the native editor’s **scripting panel**.
- Host via embedded web view (e.g. ImGui + platform WebView2 / equivalent) or a dedicated panel surface that loads Monaco assets locally — **no external browser tab required for normal editing**.

### Rejected

- **Shell-out / launch / attach to VS Code** (or another external editor) as the primary script editing workflow.
- Relying on the user’s installed VS Code for completions, diagnostics, or save round-trips.

### Integration (target behavior)

| Concern | Approach |
|---------|----------|
| **Languages** | Lua and JavaScript, matching runtime (`ENGINE_SCRIPT_LUA`, `ENGINE_SCRIPT_V8`) |
| **Completions** | Language service fed from engine **script API surface** (bindings registry / generated manifest): entities, `player` actor, player controllers, components, gameplay modules under `game/` |
| **Diagnostics** | Inline errors/squiggles from compile/parse against exposed API; refresh on edit debounce and on play/sim tick when relevant |
| **Runtime** | Editor talks to the same binding layer the game uses — no duplicate type fiction |
| **Files** | Project scripts under `game/` (and configured roots); open/save through editor asset pipeline |

### Non-goals (this decision)

- Monaco is **not** the full IDE (debugger UI, SCM, extensions marketplace).
- Babylon **master debug panel** remains separate (rendering lab), not the script panel.

### Open follow-ups

- [ ] Choose WebView host inside ImGui editor shell
- [ ] Define API manifest format for Lua + JS completions (single source from bindings)
- [ ] Wire parse/compile errors from Lua and V8 back to Monaco markers
- [ ] Offline vendoring of Monaco (no CDN dependency in shipping editor)

## Decision: mesh-vertex collision budget (250 000 vertices)

**Status:** decided  
**Date:** 2025-12-06

### Rule

| Collider intent | Under / equal 250 000 mesh **vertices** | Above 250 000 vertices |
|-----------------|----------------------------------------|-------------------------|
| **Static world / props** (author mesh-accurate) | Build **Jolt `MeshShape`** from indexed triangles (cook offline or at import; prefer counter-clockwise, clean degenerates) | **Do not** build full `MeshShape`; fall back to **AABB** (axis-aligned bounds) or **capsule** proxy (per-component author choice; default AABB for buildings/terrain chunks, capsule for long thin props) |
| **Player / character controller** | Always **`CharacterVirtual`** + **`CapsuleShape`** (or `Character`) — never triangle mesh for the avatar | Same (capsule); mesh cap does not apply to player |

250 000 is a **project budget** for “use real mesh geometry in physics,” not Jolt’s engine maximum (Jolt can hold far larger `MeshShape`s). Rationale: editor iteration and PIE must stay responsive on desktop targets; oversize meshes use cheap proxies and optional offline chunking/splitting if authors need detail.

### Editor / play-mode implications

- Collider preview in edit mode shows **proxy vs mesh** and vertex count; warn when over cap before Play.
- Play mode uses the same cooked shapes as standalone game (no duplicate physics path).

### Non-goals

- Dynamic **mesh-vs-mesh** bodies (Jolt-discouraged); moving props use convex hulls / V-HACD compounds, not raw `MeshShape`.
- Automatic mesh simplification beyond degenerate removal (optional tooling later).

## Planned: editor Play / game viewport

**Status:** research consolidated (2025-12-06); not implemented.

### Architecture patterns (references)

| Pattern | Examples | Fit for YOSE (first ship) |
|---------|----------|---------------------------|
| **In-process, snapshot restore** | [Floptle editor](https://fopull.com/floptle/docs/subsystems-editor), [Luth `IEditorHooks` + `PlayState`](https://github.com/Hekbas/Luth/blob/main/docs/development/arch/editor.md), [hades-game-engine](https://github.com/nenuadrian/hades-game-engine), [cpp-engine (Gabriel West)](https://gabrielwest.dev/engine.html) | **Preferred:** single `engine_viewer`/editor binary; `Editing \| Playing \| Paused`; scene snapshot on Play, restore on Stop; gameplay systems gated like Luth’s `m_RunGameSystems` |
| **In-process, shared app loop** | [microes PlayModeService](https://deepwiki.com/esengine/microes/4.6-game-view-and-play-mode) | Same idea; good lifecycle checklist (snapshot → inject scripts → run → restore) |
| **Out-of-process + embed/stream** | [Godot embedding](https://docs.godotengine.org/en/latest/tutorials/editor/game_embedding.html) (still separate process), [Jackdaw PIE](https://jbuehler23.github.io/jackdaw/user-guide/play-in-editor.html), [orkige](https://github.com/orkitec/orkige) | Phase 2: crash isolation, device targets; game panel streams frames + debug IPC |
| **Duplicate world (commercial)** | [Unreal PIE](https://dev.epicgames.com/documentation/en-us/unreal-engine/ineditor-testing-play-and-simulate-in-unreal-engine) (`FWorldContext`, duplicated `UWorld`) | Conceptual model: **editor world** vs **play world**; copy on Play even if both stay in-process |

### Target UX (YOSE)

- **Scene view** = edit camera + gizmos when `Editing`.
- On **Play (Test)**: same docked viewport becomes **game view** (game camera, input to `CharacterVirtual` / scripts) OR split **Game** panel; transport **Play / Pause / Step / Stop** (Floptle / Luth / Jackdaw).
- **Input routing:** when playing, viewport captures mouse/keyboard unless ImGui wants it (Luth `WantCaptureMouse` pattern).
- **bgfx:** render play world to main viewport RT; ImGui pass after (Luth render-graph ordering).

### Animation in-editor (ozz path)

- Align with `docs/handoff/README.md`: **ozz** `SamplingJob` → GPU skinning in play and optional **preview-in-editor** when paused (see Luth: `previewAnimationInEditor` on `PlayState::Editing`).
- References: [ozz skinning sample](https://github.com/guillaumeblanc/ozz-animation/blob/master/samples/skinning/sample_skinning.cc), [ozz-animation-lab](https://github.com/pham-gia-khiem/ozz-animation-lab) (D3D12+ImGui preview), **Month 4** timeline for notifies.

### Player movement (physics)

- **Jolt `CharacterVirtual`** + capsule, driven from editor play mode and shipped game ([Jolt architecture — Character controllers](https://jrouwe.github.io/JoltPhysics/)).
- Edit mode: physics **substeps off** but colliders visible/debug-draw; play mode: full `PhysicsSystem::Update` (Luth-style).

## Code-first blueprint & socket registry (Archean-style)

**Status:** foundation in `engine/blueprint/` + `engine/assets/gltf/GltfBlueprintLoader.cpp` + `engine/physics/interface/Physics.h`

| Layer | Role |
|-------|------|
| **`VehicleBlueprint` (C++)** | Source of truth: parts, colliders, named sockets/tags, `ThrusterComponent` list |
| **Blender / GLB** | Mesh colliders + Empty/bone nodes → sockets; glTF `extras` → tags |
| **Monaco / blueprint editor (planned)** | Thin UI over the same structs (no second runtime model) |
| **`PhysicsWorld` (`PhysicsJolt.cpp`)** | Jolt hidden behind `Physics.h`; `JPH_DOUBLE_PRECISION` via FetchContent Jolt build |

**Project frame:** `AuthoringAxis::GlTF_YUp` vs `Blender_ZUp_NegYForward` chosen at project creation (`VehicleBlueprint::frame`).

**Headless check:** `test_flight.exe` — pure C++ blueprint + `content/runtime/vehicles/test_thruster.gltf`.

```powershell
cmake --build .env\build --config Release --target test_flight
cd .env\build\apps\test_flight\Release
.\test_flight.exe
```

**Viewport controls (native):** Reference is **only** `C:\Unreal Projects\PZO\src\editorViewport.js` (+ play `OrbitControls` in `main.js`). Module: `engine/editor/` (`EditorModule`, `EditorViewportCamera`, `TransformGizmo`). **Not** the Polygon.js caustics example.

### OSS reuse (editor module)

| Need | Candidate | License | Fit |
|------|-----------|---------|-----|
| Transform gizmo | [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo) (bundled in [bgfx 3rdparty](https://github.com/bkaradzic/bgfx/tree/master/3rdparty/dear-imgui/widgets)) | MIT | **Best** once ImGui+bgfx renderer lands; `Manipulate(view, proj, matrix)` matches PZO W/E/R + local/world |
| View orientation HUD | ImGuizmo `ImViewGizmo` | MIT | Optional editor chrome |
| Play / debug fly cam | bgfx `examples/common/camera.cpp` | BSD-2 | Different from PZO; keep PZO logic in `EditorViewportCamera` |
| Orbit+dolly math | bgfx `examples/28-wireframe` `Camera::orbit` | BSD-2 | Reference only; PZO editor pan/freecam stays custom |
| Viewport picking | ImGuizmo (gizmo hit); mesh pick later via GPU readback or ray-triangle | — | Interim `ViewportRay.cpp` until scene pick module |

**Current:** lightweight `TransformGizmo` (lines + ray-axis) is **interim** for viewer without ImGui. **Next:** vend ImGuizmo + bgfx imgui backend per `editor-ui` ImGui shell plan; drop custom axis renderer.

**UE project launcher:** Roaming copies under `%APPDATA%\UE-Project-Launcher` are Electron *user data* only (no source). Next step: copy the original launcher *repo* into `editor/project-launcher/` and retarget to `.yose` projects.

## Related docs

- Blender / GLB / animation pipeline: `docs/handoff/README.md`
- Repo layout: root `README.md` (`editor/` = ImGui tools)