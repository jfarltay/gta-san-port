# Phase 1 — upstream engine bootstrap audit (steps 1–5)

Pinned upstream: `Almamu/sa_modern`
Commit: `31319d32a8189b4870c819669834ed42b75c428a`
License: GPL-3.0 (see upstream LICENSE). Game data and proprietary Rockstar binaries are not part of this repository.

## Step 1 — identify the real upstream lifecycle

The pinned source exposes these concrete lifecycle points:

| Responsibility | Verified upstream symbol | Source |
|---|---|---|
| one-time game/platform preparation | `CGame::InitialiseOnceBeforeRW()` | `src/Game/Core/Game.cpp` |
| RenderWare startup event | `AppEventHandler(rsRWINITIALIZE, ...)` → `Initialise3D(param)` | `src/Game/Core/Main.cpp` |
| plugin registration event | `AppEventHandler(rsPLUGINATTACH, ...)` → `PluginAttach()` | `src/Game/Core/Main.cpp` |
| game data/game startup | `TheGame()` → `CTimer::Initialise()`, `CGame::Initialise("DATA\\GTA.DAT")` | `src/Game/Core/Main.cpp` |
| per-frame simulation | `Idle()` → `CGame::Process()` | `src/Game/Core/Main.cpp` |
| per-frame 3D drawing | `Idle()` → `RenderScene()` | `src/Game/Core/Main.cpp` |
| shutdown | `AppEventHandler(rsTERMINATE, ...)` → `CGame::FinalShutdown()` | `src/Game/Core/Main.cpp` |

Important: `CGame::Initialise()` is not the complete platform boot sequence. It expects earlier memory, file, pad, RenderWare and plugin setup. Calling it directly from JNI would be an invalid shortcut.

## Step 2 — map the boot order

The Android host must eventually own this sequence:

1. Create Android host and valid EGL/GLES context.
2. Run the equivalent of `rsINITIALIZE` and `CGame::InitialiseOnceBeforeRW()`.
3. Attach the Android-compatible RenderWare plugins (`rsPLUGINATTACH`).
4. Initialize the GLES2 RenderWare device and scene (`rsRWINITIALIZE`).
5. Mount/resolve user-provided game data and configure the game's file manager.
6. Start the game state through the upstream startup path.
7. On each frame, deliver input and delta time, call the upstream game tick, then render and present.
8. On pause/surface loss, release only surface-bound resources; on final shutdown, terminate game and RenderWare in the correct order.

This is a target sequence, not yet a claim that the Android adapter invokes it.

## Step 3 — identify what cannot be reused from the Linux host

The Linux entry point is `port/linux/platform/osw_linux.cpp`. It is explicitly a Linux/Windows-compatibility host and includes Windows, D3D9, DirectInput and DirectShow headers. It must not be compiled into the Android app.

The Android port needs replacements for at least:
- application lifecycle, window/surface and EGL context ownership;
- file paths, file access and user data directories;
- input devices/pads and focus/pause handling;
- audio and streaming backends;
- video/cutscene playback;
- memory and platform services expected by the game;
- RenderWare plugin registration and GLES2 device initialization.

## Step 4 — establish the native adapter boundary

The existing `engine_runtime.cpp` remains a host-side lifecycle/input clock only. Its `on_frame()` currently does not call `CGame::Process()` or `RenderScene()`. The GLES2 pyramid is still a diagnostic renderer.

Do not add guessed declarations or call upstream methods from JNI until the required headers, initialization dependencies, and Android-compatible plugin registrations are available. The verified upstream signatures are in the pinned source, but their prerequisites are not yet satisfied.

## Step 5 — record the integration gate and acceptance checks

The current CMake options compile audited upstream Game, RenderWare and GLES2 source slices as object targets. They are compile gates; those objects are not yet linked into `gtasan_native`. This distinction is intentional because platform/plugin symbols remain unresolved.

Phase 1 acceptance:
- [x] pin and identify the exact upstream revision;
- [x] verify the real startup, frame and shutdown symbols in source;
- [x] map the host/platform units that must be replaced;
- [x] document the Android adapter's required order and ownership;
- [x] preserve the compile-only gate instead of pretending the engine is linked.

## Next phase

Phase 2 starts the actual Android platform adapter: platform services and plugin-registration dependencies first, then a controlled link attempt. The milestone is not complete until upstream symbols are linked and the Android app can call the real game lifecycle without unresolved platform dependencies.
