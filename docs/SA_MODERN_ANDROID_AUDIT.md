# sa_modern Android integration audit

Audit date: 2026-12-19

## Upstream snapshot reviewed

- Repository: https://github.com/Almamu/sa_modern
- Branch: `main`
- Reviewed tree commit: `31319d32a8189b4870c819669834ed42b75c428a`
- License declared by upstream: GPL-3.0.
- Upstream describes itself as a modernized PC GTA San Andreas 1.0 source port. It does not include the game; a compatible user-owned PC 1.0 data set is required.

This is a source/build audit only. No upstream code has been vendored or linked into this Android app yet.

## What is reusable

- The game implementation is in the shared `src/` tree.
- The Linux port in `port/linux/` already targets `aarch64`, and uses CMake.
- The Linux port includes an OpenGL ES 2 renderer based on the PC RenderWare pipeline.
- Upstream's Linux platform layer provides examples for file paths, input, window/surface, audio, movies, and user data handling.

## Android blockers

1. **Linux ARM64 is not Android ARM64.** The existing aarch64 build uses Linux/POSIX assumptions and Linux libraries; it is not an Android NDK target or Android ABI build.
2. **Platform selection is Linux-specific.** `port/linux/CMakeLists.txt` defines `PLATFORM_LINUX` and compiles Linux platform units, SDL2 window/input, OpenAL audio, FFmpeg movies, and Linux renderer integration. Android needs a distinct platform target and Android-specific lifecycle/surface integration.
3. **External libraries need Android builds.** SDL2, OpenAL Soft, FFmpeg and other dependencies must be built or supplied for Android arm64-v8a with compatible NDK settings. Linux system packages cannot be linked into an APK.
4. **Submodules must be pinned and fetched.** Upstream `.gitmodules` declares four dependencies: `scm/compiler`, `scm/sources`, `datafiles/sources`, and `thirdparty/gtasamf`. Their revisions must be preserved when obtaining the source.
5. **Game data must remain user supplied.** The Android app must not package Rockstar executables or proprietary game assets.

## Recommended integration sequence

1. Add an Android platform target in a separate directory; do not reuse Linux platform units by merely changing the target architecture.
2. Define the Android NDK toolchain, `arm64-v8a`, minimum SDK, C/C++ flags, and dependency build strategy.
3. Bridge Android `ANativeWindow` / EGL surface creation and destruction to the renderer, including context loss and recreation.
4. Port input from Android touch/gamepad events into the game's control layer.
5. Port audio and movie playback, then user-data/save paths.
6. Build a minimal native library that links a small, verified slice of upstream before attempting the full game target.
7. Keep upstream GPL-3.0 notices and provide corresponding source for any distributed derivative.

## Current GTA SAN app boundary

The existing app's JNI library, lifecycle callbacks, GL diagnostic scene, render scaling, and virtual controls are scaffolding only. They are not connected to the upstream game engine. A successful Android CI build currently verifies the launcher/prototype, not a playable GTA runtime.
