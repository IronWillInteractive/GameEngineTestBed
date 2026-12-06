# SD — Iron Will Interactive showcase workspace

[![License](https://img.shields.io/badge/License-IWI%20EULA-2b2b2b?style=flat-square)](docs/legal/EULA.md)
[![Language](https://img.shields.io/badge/Language-C%2B%2B17-00599C?style=flat-square&logo=cplusplus&logoColor=white)](Engine/project-root/)
[![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?style=flat-square&logo=windows&logoColor=white)](docs/guides/FIRST-TIME-SETUP.md)
[![WebGPU](https://img.shields.io/badge/WebGPU-Showcase%20demos-990000?style=flat-square)](index.html)
[![Rendering](https://img.shields.io/badge/Rendering-bgfx-626262?style=flat-square)](Engine/project-root/README.md)
[![Status](https://img.shields.io/badge/Status-In%20development-yellow?style=flat-square)](docs/releases/CHANGELOG.md)
[![CMake](https://img.shields.io/badge/Build-CMake-064F8C?style=flat-square&logo=cmake&logoColor=white)](Engine/project-root/)

**Studio:** [Iron Will Interactive](https://gamedev44.github.io/IronWill/)

---

## Table of Contents

- [Overview](#overview)
- [Native engine layout](#native-engine-layout)
- [Features](#features)
- [Getting started](#getting-started)
- [Docs](#docs)
- [Legal](#legal)
- [Showcase](#showcase)

---

## Overview

**SD** stands for **State of Decay** — the original inspiration for starting this engine (open environments, survival pressure, systemic gameplay). State of Decay is **not** the only target: Iron Will is building a foundation so indies can ship games **like that and many other genres** — action, exploration, physics sandboxes, and more — **quickly, efficiently, and effectively**, without losing months to tooling.

This repository is a v1 **showcase** workspace: native **C++17** viewer, **bgfx** rendering, and **WebGPU** browser demos. It is **not** a finished, shrink-wrapped game engine product yet.

```mermaid
flowchart TB
  subgraph repoRoot["Repository root"]
    Setup["setup-engine.ps1"]
    Scripts["scripts/setup-engine.bat"]
    Docs["docs/"]
    Page["index.html"]
    Loader["showcase/"]
    Demos["demos/ WebGPU slides"]
    Page --> Loader --> Demos
  end

  subgraph proj["Engine/project-root"]
    RootCmake["CMakeLists.txt"]
    subgraph coreDir["core/ · CMakeLists.txt"]
      CoreLib["engine_platform<br/>engine/core · engine/platform"]
    end
    subgraph modDir["modules/ · CMakeLists.txt"]
      Blueprint["engine/blueprint"]
      Assets["engine/assets"]
      Render["engine/render · bgfx vcpkg + shaders"]
      Physics["engine/physics · Jolt FetchContent"]
      Editor["engine/editor"]
      Blueprint --> Assets --> Render
      Blueprint --> Physics
      CoreLib --> Editor
      Render --> Editor
    end
    subgraph appsDir["apps/"]
      ViewerSrc["viewer/ CMakeLists.txt · main.cpp"]
      TestFlight["test_flight/ optional"]
    end
    RootCmake --> coreDir
    RootCmake --> modDir
    RootCmake --> appsDir
    Editor --> ViewerSrc
    Render --> ViewerSrc
    CoreLib --> ViewerSrc
    Assets --> ViewerSrc
    Physics --> TestFlight
    ViewerSrc --> ViewerExe[".env/build/.../engine_viewer.exe"]
  end

  Setup --> RootCmake
  Scripts --> Setup
  Docs -.-> proj
  Docs -.-> repoRoot
  Demos -.->|"browser only; not C++"| Viewport["WebGPU viewport · Bismuth-class"]
  Render -.-|"bgfx family; different binary"| Viewport
```

```text
GameEngineTestBed/
├── README.md
├── index.html
├── .gitignore
├── .gitattributes
├── setup-engine.ps1          # entry → Engine/project-root/setup-all.ps1
├── scripts/
│   └── setup-engine.bat
├── showcase/
│   ├── showcase-iframe.mjs
│   └── showcase-bg.mjs
├── demos/                    # WebGPU slides (sky, skinning, volumetric, jolt)
├── docs/
│   ├── guides/               # FIRST-TIME-SETUP.md, MODULAR-ARCHITECTURE.md
│   ├── legal/                # EULA.md, THIRD_PARTY.md, …
│   └── releases/             # CHANGELOG.md, RELEASE-v1.md
└── Engine/
    └── project-root/
        ├── CMakeLists.txt
        ├── setup-all.ps1
        ├── apps/
        │   ├── viewer/       # engine_viewer (main.cpp)
        │   └── test_flight/
        ├── core/
        │   ├── CMakeLists.txt
        │   └── engine/
        │       ├── platform/
        │       └── core/
        └── modules/
            ├── CMakeLists.txt
            └── engine/
                ├── render/   # bgfx + shaders/
                ├── physics/  # Jolt
                ├── editor/
                ├── assets/
                └── blueprint/
```

| Area | Location |
|------|----------|
| Engine + viewer | `Engine\project-root\` (`core\`, `modules\`) |
| Documentation | `docs\` |
| Browser demos | `demos\` |
| Slideshow loader | `showcase\` |

Open the repo root in Visual Studio, VS Code, or your preferred editor (local workspace files stay untracked).

---

## Native engine layout

Under `Engine\project-root\`, sources split into **`core\`** (platform + shared `engine/core` headers) and **`modules\`** (separate CMake static libs: **render**, **physics**, **editor**, **assets**, **blueprint**). Headers stay `#include <engine/...>`; only the on-disk folders moved.

We only decouple where it helps: physics does not link rendering; the viewer app links editor + render together on purpose. Tight chains stay — assets→blueprint, render→assets, editor→render+platform.

Full detail: [docs/guides/MODULAR-ARCHITECTURE.md](docs/guides/MODULAR-ARCHITECTURE.md)

---

## Features

- **Native GLB viewer** — GLFW window, fly camera, toolbar/gizmo overlay, mesh load loop (`engine_viewer.exe` after setup).
- **bgfx rendering module** — `modules/engine/render` (paths also summarized in [index.html](index.html)).
- **One-command setup** — `setup-engine.ps1` rebuilds gitignored `.env`, vcpkg deps, and the viewer binary on Windows.
- **Web showcase** — GitHub Pages–ready [index.html](index.html) with live slides: sky, skinning, volumetric, Jolt physics (`showcase/showcase-iframe.mjs`).
- **Honest scope** — public milestone record, changelog, and third-party attribution in `docs/`.

---

## Getting started

### First-time setup

Rebuilds gitignored `.env` and the viewer executable:

```powershell
.\setup-engine.ps1 -Viewer
```

Or double-click **`scripts\setup-engine.bat`**. Environment check only:

```powershell
.\setup-engine.ps1 -Doctor
```

Full walkthrough: [docs/guides/FIRST-TIME-SETUP.md](docs/guides/FIRST-TIME-SETUP.md)

### Run the viewer

After a successful build:

`Engine\project-root\.env\build\apps\viewer\Release\engine_viewer.exe`

Engine-specific notes: [Engine/project-root/README.md](Engine/project-root/README.md)

---

## Docs

| Path | Purpose |
|------|---------|
| [docs/README.md](docs/README.md) | Documentation index |
| [docs/guides/FIRST-TIME-SETUP.md](docs/guides/FIRST-TIME-SETUP.md) | Setup, doctor, troubleshooting |
| [docs/guides/MODULAR-ARCHITECTURE.md](docs/guides/MODULAR-ARCHITECTURE.md) | Core vs modules, CMake targets |
| [docs/releases/CHANGELOG.md](docs/releases/CHANGELOG.md) | Step-by-step history |
| [docs/releases/RELEASE-v1.md](docs/releases/RELEASE-v1.md) | v1 release notes |

---

## Legal

| Document | Description |
|----------|-------------|
| [docs/legal/EULA.md](docs/legal/EULA.md) | End User License Agreement |
| [docs/legal/LICENSE-IWI-SOURCE-AVAILABLE.md](docs/legal/LICENSE-IWI-SOURCE-AVAILABLE.md) | Iron Will source-available terms (draft) |
| [docs/legal/THIRD_PARTY.md](docs/legal/THIRD_PARTY.md) | Third-party licenses and notices |

The showcase site also links to a privacy policy at `docs/legal/PRIVACY.md` when that file is published.

---

## Showcase

The public v1 record — metrics, controls, and milestone changelog — lives in **[index.html](index.html)**.

- **Slideshow:** `showcase/showcase-iframe.mjs` (optional legacy background: `showcase/showcase-bg.mjs`)
- **Demo pages:** `demos/sky.html`, `skinning.html`, `volumetric.html`, `jolt.html`

Serve locally from the repo root (for example `npx serve -p 4173`) and open `/index.html` to preview before GitHub Pages.