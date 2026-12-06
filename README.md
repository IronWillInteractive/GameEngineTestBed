# SD — Iron Will Interactive showcase workspace

**Studio:** [Iron Will Interactive](https://gamedev44.github.io/IronWill/)

**SD** stands for **State of Decay** — the original inspiration for starting this engine (open environments, survival pressure, systemic gameplay). State of Decay is **not** the only target: Iron Will is building a foundation so indies can ship games **like that and many other genres** — action, exploration, physics sandboxes, and more — **quickly, efficiently, and effectively**, without losing months to tooling.

v1 **showcase** workspace (engine viewer + web demos + examples). **Not** a shipped game engine product yet.

## Showcase record (web)

Full v1 metrics, step-by-step changelog, and controls: **[index.html](index.html)** (GitHub Pages–ready; live demos via `showcase/showcase-iframe.mjs` (legacy `showcase/showcase-bg.mjs` optional).

## Start here

| What | Where |
|------|--------|
| Engine + viewer | `Engine\project-root\` |
| Docs (plan, legal, releases) | `docs\` |
| Moved clutter (review pre-push) | `MISC_before_delete\` |

Open this folder in Visual Studio, VS Code, or your preferred editor (local workspace files stay untracked).

## First-time setup (rebuilds gitignored `.env` + viewer exe)

```powershell
.\setup-engine.ps1 -Viewer
```

Or double-click **`scripts\setup-engine.bat`**. Doctor only: `.\setup-engine.ps1 -Doctor`  
Details: `docs\guides\FIRST-TIME-SETUP.md`

## Run the viewer

`Engine\project-root\.env\build\apps\viewer\Release\engine_viewer.exe`  
More: `Engine\project-root\README.md`