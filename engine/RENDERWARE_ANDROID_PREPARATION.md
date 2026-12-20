# RenderWare Android preparation

## Source baseline
- Upstream: `Almamu/sa_modern`
- Pinned revision: `31319d32a8189b4870c819669834ed42b75c428a`
- Source root: `src/RenderWare`
- The current upstream inventory audit found 96 RenderWare C translation units before platform exclusions.

## Build target
The Android native build now enables both C and C++ languages. RenderWare is compiled as its own object target:
- Target: `gtasan_upstream_renderware_core`
- Language mode: GNU C99 (`C_STANDARD 99`, extensions enabled)
- Included in: `gtasan_native` through object files
- Common upstream include roots: `src`, `src/RenderWare`, `src/RenderWare/include`

## Platform exclusions
The source filter imports the pinned upstream `port/linux/platform-units.cmake` inventory. RenderWare D3D9 units are excluded because the Android renderer path is the GLES2/RWMBR implementation, not the D3D9 driver. This includes D3D9 driver files, D3D9 plugin implementations, and x86-specific skinning/matrix units. The corresponding GLES2/RWMBR code is separately selected by the renderer slice.

## Important distinction
A successful Android APK build is not proof that RenderWare is initialized or rendering in-game. The remaining work includes:
1. Validate the exact RenderWare object compilation and final native symbol/link behavior on a clean CMake configure.
2. Add Android-safe implementations for platform-dependent file, thread, timing, and device services.
3. Initialize the RenderWare engine/device only after the Android EGL context is current.
4. Connect the game camera/world lifecycle and verify real game data loading.

## Safety of assets
No proprietary GTA game data is included. Runtime testing requires compatible game data supplied by the user.
