# Iron Will Engine — v1 showcase viewer

[![C++](https://img.shields.io/badge/C++-20-blue?style=flat-square&logo=cplusplus&logoColor=white)](#)
[![bgfx](https://img.shields.io/badge/bgfx-D3D11-2d6?style=flat-square)](#)
[![CMake](https://img.shields.io/badge/CMake-3.24+-064?style=flat-square&logo=cmake&logoColor=white)](#)

**v1 is a showcase**, not a game-ready engine: run the GLB viewer, fly, gizmo, read the source. I (Risk / Asterisk, Iron Will Interactive) built this so you can *see* what we’re making.

---

## Table of Contents

- [Quick start](#quick-start)
- [Controls](#controls)
- [Project layout](#project-layout)
- [Distribution](#distribution)

---

## Quick start

**New clone — auto dependency check + build:**

```powershell
.\setup-all.ps1 -Viewer
```

**Already configured:**

```powershell
cmake --build .env\build --config Release --target engine_viewer
.\.env\build\apps\viewer\Release\engine_viewer.exe
```

From repo root use `..\..\setup-engine.ps1 -Viewer` (or `..\..\scripts\setup-engine.bat`). Full guide: `..\..\docs\guides\FIRST-TIME-SETUP.md`

---

## Controls

| Input | What you get |
|-------|----------------|
| Scroll wheel | Fly speed ±0.5 u/s (1–64); toolbar + title bar |
| RMB + WASD | Fly; Shift/Ctrl speed **only** with RMB+W or S |
| G / R / S | Translate / rotate / scale gizmo (not while RMB flying) |
| Ctrl+Z | Undo gizmo |
| Ctrl+Y or Ctrl+Shift+Z | Redo |
| MMB | Pan |
| `` ` `` | Toggle editor orbit vs fly modes |
| Esc | Quit |

Top-left overlay: base color, wireframe, fly speed.

---

## Project layout

```text
Engine/project-root/
├── apps/viewer/          # engine_viewer.exe entry
├── core/engine/          # platform + shared core headers
├── modules/engine/       # render, physics, editor, assets, blueprint
├── content/runtime/      # GLB + textures copied next to exe on build
├── scripts/              # capture helpers
├── docs/                 # handoff + editor notes
└── .env/build/           # local build (gitignored)
```

---

## Distribution

See `DISTRIBUTION.md`. License (draft): `docs\legal\LICENSE-IWI-SOURCE-AVAILABLE.md` at SD repo root (**IronWill review**).