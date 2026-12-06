# Distribution — v1 showcase build

## What I ship in v1

1. **Portable run folder** — everything beside `engine_viewer.exe` to double-click and run.  
2. **Full source tree** — `Engine\project-root` (and SD workspace root) so you can change engine code.

This is **not** “drop-in game engine for shipping a title.” It’s **see it, run it, fork it** under our license.

## Portable folder (after Release build)

Zip these paths relative to `apps\viewer\Release\`:

- `engine_viewer.exe`
- `shaders\bin\*.dx11.bin`
- `content\runtime\characters\` (GLB + base color PNG)
- Any MSVC runtime DLLs your PC needs (document if a tester machine fails to start)

## Source zip

From `C:\Users\herre\Downloads\SD`:

- Include: `Engine\`, `examples\`, `docs\`, `README.md`, `SD.code-workspace`
- Exclude: `Engine\project-root\.env\build`, `MISC_before_delete\`, `.vscode\`, `.cursor\`, `*.code-workspace`

## Rebuild from source

```powershell
cmake --build "Engine\project-root\.env\build" --config Release --target engine_viewer
```

vcpkg baseline: project manifest under `Engine\project-root\vcpkg.json`.