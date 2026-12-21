# Phase 7A — Android game lifecycle bridge

This phase adds the lifecycle boundary that the Android render worker will use
once the Android platform replacements are available.

## Upstream lifecycle being mirrored

The pinned `Almamu/sa_modern` source uses these entry points:

1. `AppEventHandler(rsINITIALIZE)` calls `CGame::InitialiseOnceBeforeRW()`.
2. `AppEventHandler(rsPLUGINATTACH)` calls `PluginAttach()`.
3. `AppEventHandler(rsRWINITIALIZE)` calls `Initialise3D(param)`.
4. `TheGame()` initializes `CTimer` and calls `CGame::Initialise("DATA\\GTA.DAT")`.
5. Each idle frame processes the game and renders the scene.
6. Termination calls RenderWare shutdown and `CGame::FinalShutdown()`.

## What changed

- Added a typed callback table for those Android lifecycle boundaries.
- Added ordered initialization, frame processing/render dispatch, surface-loss
  handling, and shutdown sequencing.
- Connected the native engine runtime to the lifecycle bridge.
- Exposed the lifecycle state in the Android status string.
- Added a static contract test to prevent the Android host from claiming that
  GTA is running before platform callbacks have been installed.

## Important limitation

This is the lifecycle bridge, not yet the completed platform binding. The
pinned PC-oriented engine still needs Android implementations for RenderWare
device initialization, file/streaming services, and renderer/platform calls.
Until those implementations install the complete callback table, status stays
`waiting-for-platform`; no fake game frames are reported and no unsupported
upstream initialization is attempted.
