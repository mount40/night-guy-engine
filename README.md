# night-guy-engine

A small game engine written from scratch in C++, in the spirit of
Handmade Hero: no third-party engine, no STL-heavy abstractions, just a
platform layer, a game layer and a renderer, each kept thin enough to read
in one sitting.

**Status: work in progress.** The Windows path (Win32 + Direct3D 12) builds
and runs. The Linux platform layer (X11 + GLX) is an earlier experiment and
does not yet build against the current core.

## What is in it

| Area | Where | What it does |
| --- | --- | --- |
| Platform layer (Windows) | `src/win32/` | Window and message loop, console attach for logging, a frame timer on `QueryPerformanceCounter`, file I/O. |
| Memory | `src/memory.*`, `win32_main.cpp` | All game memory is reserved once at start-up with `VirtualAlloc`, split into a persistent and a transient block. Transient arenas are carved out of the second block; nothing is allocated per frame. |
| Renderer | `src/renderer/` | Direct3D 12: device and swap chain, command queue and list, root signature and pipeline state, and fence-based CPU/GPU synchronisation. |
| Math | `src/math/` | Hand-written `vec2`, `vec3`, `vec4` and `mat44` types with the usual operators. |
| Game layer | `src/night_guy.*`, `src/sprite.*` | The platform calls one entry point, `game_update_render(memory, buffer, dt)`, so the game never talks to the OS directly. |
| Platform layer (Linux) | `src/linux/` | X11 window with a GLX / OpenGL context. Experimental; see status above. |

## Building (Windows)

From an *x64 Native Tools Command Prompt for VS 2022*:

```bat
build.bat
```

The script compiles everything with `cl`, links against `d3d12.lib`,
`dxgi.lib` and `d3dcompiler.lib`, and starts the executable from `build/`.
If you run it from a plain prompt instead, edit the `vcvars64.bat` path at
the top of the script to match your Visual Studio install.

`build.sh` is the matching script for the Linux layer and is kept for
reference while that layer is brought back up to date.

## Why

To understand what an engine actually has to do (owning memory, talking to
the OS, feeding a modern GPU API) without anything hiding it.
