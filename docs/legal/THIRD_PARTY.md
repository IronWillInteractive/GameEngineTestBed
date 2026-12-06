# Third-party components

The engine viewer links against (non-exhaustive; see vcpkg / CMake):

| Component | Use | Typical license |
|-----------|-----|-----------------|
| bgfx, bx, bimg | Rendering | BSD-2 / permissive (see upstream) |
| GLFW | Windowing | zlib/libpng style |
| glm | Math | MIT |
| cgltf / asset loaders | GLB | MIT / public domain (see `engine/assets`) |
| Lua / sol / duktape (if enabled in other targets) | Scripting | respective upstream |

You must comply with each library’s license when you redistribute binaries or source.