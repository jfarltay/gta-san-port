# Phase 8A — Android-independent platform services

This slice replaces desktop-independent platform helpers with Android-safe
implementations and compiles them as part of the pinned upstream Game object
target.

Implemented:
- Monotonic millisecond timer using `CLOCK_MONOTONIC`.
- RenderWare memory callback table backed by the upstream `CMemoryMgr`.
- Windows-style game path separator and path-copy normalization, matching the
  upstream Linux port's behavior for the game's asset paths.
- RenderWare path-buffer release and a lifecycle-safe platform termination hook.

Intentionally not implemented by this slice:
- `psInitialize`, `psInstallFileSystem`, and `psSelectDevice`: they require
  the Android app-private game-data mount, user-save directory, and input
  services to be wired into the upstream startup sequence.
- RenderWare device selection, camera begin/present, native texture capability,
  and GLES device registration: these must be implemented against the actual
  Android EGL context and the pinned GLES2 renderer, not desktop stubs.
- SDL/window APIs, Direct3D9 gamma, DirectInput, and PC dialogs are not pulled
  into the Android target.

The source is compiled but is not linked into `libgtasan_native.so` yet.
This is an incremental platform layer, not a playable build.
