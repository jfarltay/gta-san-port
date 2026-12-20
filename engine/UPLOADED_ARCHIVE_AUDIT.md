# Uploaded sa_modern archive audit

Archive inspected: `sa_modern-main.zip` (uploaded 2026-12-20).
SHA-256: `1e142b93670e05397dd9d68840ec6ba2acd097a8fab81ec1e909576db7c9f776`.
ZIP integrity: passed (5,329 entries; no corrupt member).

## What is present

- Upstream game source: 378 C/C++ translation units under `src/Game`.
- RenderWare source: 96 C/C++ translation units under `src/RenderWare`.
- Linux port renderer: 166 files under `port/linux/renderer`; its CMake configuration selects the RWMBR GLES2 renderer.
- Public RenderWare headers are in `src/RenderWare/include`.
- Upstream project identifies itself as GTA San Andreas PC 1.0 source and explicitly requires the user's own compatible game copy/data.

## Important archive limitation

The ZIP contains the four submodule directory placeholders but no files inside them:
- `scm/compiler`
- `scm/sources`
- `datafiles/sources`
- `thirdparty/gtasamf`

This is expected for a GitHub source ZIP: it does not include Git submodule contents. A recursive Git checkout at the project's pinned upstream commit is required to fetch those dependencies and preserve their exact gitlink revisions.

## Android integration status

The included Linux port is not an Android port. Its CMake target compiles the game and RenderWare sources with `PLATFORM_LINUX`, Linux compatibility headers, and Linux platform services. The GLES2 renderer is wired through SDL2 and an SDL-created GL context. Android needs a separate platform layer and EGL/Android native-window integration, plus Android audio, filesystem, threading, input, and lifecycle adapters.

Therefore, this archive is a useful source base, but copying its Linux executable/platform layer into the Android app would be incorrect. The existing Android project must link the portable Game and RenderWare source groups only after replacing the Linux-specific dependencies. The existing GLES2 compile slice is not proof that the game core is linked or playable.

## Next integration sequence

1. Fetch the pinned upstream commit recursively, including all four submodules.
2. Generate an Android source manifest from the upstream Linux source lists, excluding Linux platform units and D3D9-only units.
3. Add Android platform adapters and the Android EGL/GLES2 context.
4. Link Game + RenderWare + selected renderer into the Android native library.
5. Wire the existing touch/gamepad/gyro input bridge into the actual game control path.
6. Load game data from a user-provided compatible PC 1.0 installation; do not bundle proprietary assets.
7. Build and test on ARM64 Android, then validate startup, rendering, audio, input, saves, and missions.

No claim is made here that the game core has already been integrated or that the current diagnostic APK is playable.
