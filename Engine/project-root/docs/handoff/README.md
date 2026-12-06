# Blender / GLB → Engine Handoff

Authoring stays in **GLB**. Runtime animation uses **ozz** binaries baked offline. Rendering uses **bgfx** (meshes + skinning palette).

## Coordinates and scale

| Stage | Up axis | Units |
|-------|---------|-------|
| glTF / GLB | +Y | meters |
| Blender export | +Y, apply transforms | meters (UE-style rigs often need `0.01` scale if authored in cm) |
| Engine viewer (M1) | +Y | meters |

## MVP (Month 1) — static bind pose

- **Source:** `content/runtime/characters/*.glb`
- **Loader:** `cgltf` (`engine/assets/gltf/GltfStaticMesh.cpp`)
- **Draw:** CPU-skinned rest pose → flat-lit mesh in `engine_viewer` (no textures yet)
- **No ozz at runtime yet** — bind pose only

## Animation (Month 2+) — ozz pipeline

ozz is **sampler + math**, not a blend tree or renderer. See [overview](https://guillaumeblanc.github.io/ozz-animation/documentation/) and [playback sample](https://guillaumeblanc.github.io/ozz-animation/samples/playback/).

```text
GLB (authoring)
  → gltf2ozz (offline, tools/bake)
  → *.ozz skeleton + *.ozz clips
  → runtime: SamplingJob → LocalToModelJob
  → joint palette × inverse bind → GPU skinning (bgfx)
```

### Offline bake (after building ozz tools)

Build `gltf2ozz` from [ozz-animation](https://github.com/guillaumeblanc/ozz-animation/) (`ozz_animation_tools`). vcpkg does not ship ozz; use **FetchContent** or a git submodule under `third_party/ozz-animation`.

```powershell
gltf2ozz --file="content/runtime/characters/SKM_BASP_SandboxCharacter.glb" `
  --config_file="tools/bake/gltf2ozz.character.json"
```

Config template: `tools/bake/gltf2ozz.character.json`. Toolset docs: [ozz toolset](https://guillaumeblanc.github.io/ozz-animation/documentation/toolset/).

### Runtime loop (per character, each frame)

1. `ozz::io::IArchive` → load `ozz::animation::Skeleton` and `ozz::animation::Animation` from `.ozz` files.
2. `SamplingJob` — animation + time + `SamplingJob::Context` → local-space `SoaTransform[]`.
3. `LocalToModelJob` — skeleton + locals → model-space `Float4x4[]` (one matrix per joint, depth-first order).
4. **Remap** — glTF `JOINTS_0` indices follow `skin.joints`; ozz uses skeleton depth-first order. Build a **name → index** map once at load and reorder palette rows to match mesh weights.
5. **Skin** — for each joint `j`: `palette[j] = modelMatrix[j] * inverseBind[j]` (same as glTF; upload to shader as `mat4` array or texture — see below).

Reference implementation walkthrough: [Animation playback sample](https://guillaumeblanc.github.io/ozz-animation/samples/playback/).

### Blending (engine-owned)

ozz provides `ozz::animation::BlendingJob` and additive layers; **your** `engine/animation/layers` module owns state machines and masks (Month 2 plan). ezEngine-style usage: playback + blend + additive, IK later ([issue #175 — jankrassnigg / ezEngine](https://github.com/guillaumeblanc/ozz-animation/issues/175)).

## Engine integration references (community)

| Project | Takeaway |
|---------|----------|
| [SupernovaEngine / MeshConverter](https://github.com/skaarj1989/SupernovaEngine/tree/master/tools/MeshConverter/src) | Offline assimp → ozz; joint remap at import |
| [floooh sokol ozz samples](https://floooh.github.io/sokol-html5/ozz-skin-sapp.html) | `SamplingJob` + GPU skinning; [instancing + bone texture](https://floooh.github.io/sokol-html5/ozz-skin-sapp.html) for many agents |
| [FilamentOzz](https://github.com/CU-Production/FilamentOzz) | Renderer-agnostic ozz + modern GPU backend |
| [NativeAnimationFrameworkSF](https://github.com/Deweh/NativeAnimationFrameworkSF/) | Ozz blended into existing game animation graph |
| [#175 thread](https://github.com/guillaumeblanc/ozz-animation/issues/175) | Shipped titles (e.g. Lumote), hobby engines, importer patterns |

## Binary asset layout (target)

```text
content/runtime/characters/
  SKM_BASP_SandboxCharacter.glb          # source
  SKM_BASP_SandboxCharacter_skeleton.ozz
  SKM_BASP_SandboxCharacter_<clip>.ozz
```

Mesh vertices/weights stay in GLB (or a future cooked mesh `.bin`); only **skeleton + clips** go ozz.

## Naming

- GLB: `SKM_<Role>_<Name>.glb`
- Skeleton: same stem + `_skeleton.ozz`
- Clip: same stem + `_<clip>.ozz`

## Notifies and locomotion (later)

- Animation notifies: sidecar JSON keyed by clip name + time (editor timeline, Month 4).
- Locomotion / pose search: `engine/animation/locomotion` + `pose_search` (Month 5); ozz clips feed blend parameters only.

## Lighting reference (Babylon → bgfx)

**CDN (start here):** `editor/babylon-lab/cdn/` — no npm; scripts from `cdn.babylonjs.com`. Pages `01`–`05` + master debug panel (`05-master.html`). Serve: `npx serve editor/babylon-lab/cdn -p 8787`.

**Vite Babylon:** `editor/lighting-lab-babylon/` — same logic as CDN master + Inspector (`I`).

**Three.js reference:** `editor/lighting-lab/` — WebGPU SSGI + TRAA (tuning reference for bgfx compute).

| Phase | Stack | Role |
|-------|-------|------|
| Now | Babylon.js 7 (WebGPU or WebGL2) | Stable master debug panel; match look before C++ |
| Next | bgfx compute passes | Port SSAO / SSR / composite from Babylon settings |
| Target GI | [Split RC](https://arxiv.org/abs/2607.20384) + optional Babylon FrameGraph SSGI task | Replace screen-only GI when probes land in engine |

Reference C++ implementations: [chandra](https://github.com/entropylost/chandra) (paper), [Rubenschuit/vulkan_engine](https://github.com/Rubenschuit/vulkan_engine) (engine integration). SSGI is the bridge until SRC lands in `engine/render/`.

## Editor UI (native + scripting)

Phase split (Babylon labs vs ImGui shell) and **Monaco embedded script panel** (not VS Code shell-out): see **`../editor-ui.md`**.

## Open items

- [ ] Add `third_party/ozz-animation` + CMake option `ENGINE_ANIM_OZZ`
- [ ] `tools/bake` script invoking `gltf2ozz` on content changes
- [ ] GPU skinning shader (palette in uniform buffer or bone texture)
- [ ] Joint index remap table GLB ↔ ozz at mesh load