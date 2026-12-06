# First-time setup (Windows)

Everything gitignored (`.env\`, build outputs, `engine_viewer.exe`) comes back from **one script**.

## Quickest path

1. Install [App Installer](https://apps.microsoft.com/store/detail/app-installer/9NBLGGH4NNS1) (for `winget`) if you do not have it.
2. From **repo root**, double-click `scripts\setup-engine.bat`  
   **or** in PowerShell:

```powershell
cd "C:\path\to\SD"
.\setup-engine.ps1 -Viewer
```

That installs (if missing): **Git**, **CMake**, **MSVC Build Tools**, clones **vcpkg** into `Engine\project-root\.env\vcpkg`, runs **CMake configure** (pulls **bgfx, GLFW, glm, cgltf** from `vcpkg.json`), and builds **`engine_viewer.exe`**.

## Check without installing

```powershell
.\setup-engine.ps1 -Doctor
```

Exit code **0** = ready to build; **1** = run setup without `-Doctor`.

## Rebuild from scratch

```powershell
.\setup-engine.ps1 -Reconfigure -Viewer
```

## Run after build

```powershell
Engine\project-root\.env\build\apps\viewer\Release\engine_viewer.exe
```

Or: `Engine\project-root\scripts\Launch-EngineViewer.ps1`

## What you need on the machine

| Tool | Why |
|------|-----|
| Git | clone vcpkg |
| CMake | configure engine |
| MSVC (VS Build Tools) | compile C++ / D3D11 via bgfx |

No global vcpkg required — it lives under `.env\`.

**Note:** `.vscode\`, `.cursor\`, and `*.code-workspace` are gitignored — create them locally; never commit editor or assistant tooling.