# Phase 7B — Concrete sa_modern lifecycle adapter

This phase replaces the generic callback contract with the exact event sequence
used by the pinned upstream source and compiles the adapter against upstream
headers.

## Actual upstream sequence

1. `RsEventHandler(rsINITIALIZE)`: `AppEventHandler` calls
   `CGame::InitialiseOnceBeforeRW()` and the platform's `RsInitialize()`.
2. `RsEventHandler(rsRWINITIALIZE, native_display)`: upstream performs
   RenderWare engine startup, plugin attachment, device selection, and
   `CGame::InitialiseRenderWare()`.
3. `CTimer::Initialise()` followed by `CGame::Initialise("DATA\\GTA.DAT")`.
4. Each frame calls upstream `Idle(TRUE)`, which updates the timer, runs
   `CGame::Process()`, services audio, prepares the render list, calls
   `RenderScene()`, and ends the frame.
5. Android calls `CGame::ShutdownRenderWare()` and `RsRwTerminate()` directly,
   matching upstream teardown while avoiding the PC-only D3D9 gamma-ramp branch.
6. Android calls `CGame::FinalShutdown()` directly, avoiding the PC-only Discord
   presence callback in the generic termination event.

## Android integration boundary

- The render worker now passes a live, retained `ANativeWindow` into the
  runtime startup boundary.
- Game frame dispatch occurs after clearing the EGL back buffer and before
  swapping it to the display.
- The concrete adapter is compiled as part of the pinned upstream Game object
  target. A weak registration hook allows it to install itself automatically
  when the adapter is later linked into the Android shared library.
- The adapter is not yet linked into `libgtasan_native.so`: Android
  implementations are still required for upstream `psInitialize`,
  `psGetMemoryFunctions`, `psInstallFileSystem`, RenderWare device selection,
  native texture support, input attachment, and the platform's raster/present
  functions. The lifecycle stays `waiting-for-platform` until those are
  provided; the app does not claim that GTA is running prematurely.
