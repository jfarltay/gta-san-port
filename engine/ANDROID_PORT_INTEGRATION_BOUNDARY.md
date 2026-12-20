# Android port: first integration boundary

This document records the first source-level integration decision for GTA SAN.

## Confirmed upstream facts

- The pinned upstream is `Almamu/sa_modern` at `31319d32a8189b4870c819669834ed42b75c428a`.
- Upstream's Linux port is a complete desktop application target, not an Android target.
- Its Linux CMake build compiles the shared game and RenderWare sources together with Linux platform units, SDL2 window/input, platform audio, movie support, and the RWMBR GLES2 renderer.
- The upstream README requires the user's own compatible GTA San Andreas PC 1.0 game data. The repository does not contain the game data.
- The current Android project has its own Android lifecycle, EGL surface, input and storage scaffolding. Its current native runtime is still a diagnostic lifecycle/frame scaffold, not the GTA game loop.

## Decision

Do not try to link the entire Linux executable or its platform layer into the Android shared library. The Android port must reuse the portable game/RenderWare code and the GLES2 renderer while replacing desktop platform services with Android implementations.

## Integration order

1. **Build graph audit (this milestone):** identify the upstream source groups and platform-only dependencies; keep the existing Android app build independent from desktop SDL/Linux code.
2. **Portable core target:** create a separate CMake object/library target for shared game and RenderWare units, driven by a reviewed Android source manifest rather than broad globs.
3. **Platform adapter boundary:** implement Android replacements for paths/files, threading/synchronization, window/surface, input, audio, timing, and user settings.
4. **Renderer bridge:** connect the existing Android EGL context to the upstream GLES2 renderer and its RenderWare device initialization.
5. **Game startup:** initialize the game with validated user-owned PC 1.0 data and compiled script/data dependencies.
6. **Runtime verification:** launch to the game frontend, then test input, audio, save paths, missions, and device stability.

## Current milestone status

- Pinned source checkout and submodule revisions are verified by CI.
- The existing opt-in GLES2 compile slice is a compile-only check. It does not link a playable game and does not initialize the upstream game loop.
- No proprietary game files are stored in GitHub or CI.
- The next code milestone is the portable-core source manifest and platform-dependency audit. Do not label the app playable until the upstream game loop is linked and a real game-data launch is verified.
