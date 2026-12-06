# Modular engine layout

Native code lives under `Engine/project-root/`. Public headers keep the `#include <engine/...>` prefix; physical folders split **core** (always-on infrastructure) from **modules** (link-time pluggable libraries).

## Core (`core/engine/`)

| Area | Role |
|------|------|
| `core/engine/platform/` | GLFW window, input hooks — `engine_platform` |
| `core/engine/core/` | Shared types and future ECS/time/logging stubs (`Object.hpp`, placeholder dirs) |

**Coupling:** Core stays small. Platform does not pull bgfx, Jolt, or editor code.

## Modules (`modules/engine/`)

Each module is a separate static library in `modules/CMakeLists.txt`. You link only what the app needs (`engine_viewer` links editor + render + assets; `test_flight` links physics + assets).

| Module | CMake target | Purpose |
|--------|----------------|---------|
| `blueprint/` | `engine_blueprint` | Data-driven vehicle/actor descriptions |
| `assets/` | `engine_assets` | GLTF mesh + blueprint loading |
| `physics/` | `engine_physics` | Jolt-backed simulation (`physics/interface/Physics.h`) |
| `render/` | `engine_render` | bgfx meshes, textures, shader sources |
| `editor/` | `engine_editor` | Viewport camera, gizmo, toolbar, scene grid |

**Intentional tight links (not “forced loose”):**

- `engine_assets` → `engine_blueprint` (loaders resolve blueprint data).
- `engine_render` → `engine_assets` (meshes and textures at draw time).
- `engine_editor` → `engine_platform` + `engine_render` (viewer UI draws through the same render path).
- `engine_physics` → `engine_blueprint` (bodies tied to blueprint definitions).

Physics does **not** link render; optional apps can use physics without the viewer stack.

## Planned stubs

Under `modules/engine/` only as placeholders today: `animation/`, `net/`, `nav/`, `script/`, `api/`. They compile into no target until implemented.

## Includes and CMake

```cmake
# Both roots are on the include path:
set(ENGINE_INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/core ${CMAKE_SOURCE_DIR}/modules)
```

Example: `core/engine/platform/Window.hpp` → `#include <engine/platform/Window.hpp>`.

Shader build path: `modules/engine/render/shaders/` (see `apps/viewer/CMakeLists.txt`).

## Apps

| App | Linked modules |
|-----|----------------|
| `apps/viewer/engine_viewer` | editor, platform, render, assets (+ blueprint via assets) |
| `apps/test_flight` | physics, assets, blueprint |

Game-specific rules remain under `game/`; they are not engine modules.