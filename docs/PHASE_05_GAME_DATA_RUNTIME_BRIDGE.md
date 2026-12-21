# Phase 5 — Game-data to native runtime bridge

## Goal

Make the app's already-imported, user-supplied PC game-data directory available
to the native Android file adapter in a repeatable and validated way. This
phase does not bundle or download Rockstar files and does not claim that the
GTA game engine is linked or playable.

## Batch implementation

1. **Startup reconnection** — on launcher creation, inspect the app-private
   `filesDir/game-data` directory and attempt to mount it into the native
   game-data adapter. This survives process death and device restart because
   the imported files live in app-private storage.
2. **Post-import reconnection** — after folder/ZIP import completes, run the
   same mount and validation path instead of only refreshing a Kotlin-side
   label.
3. **Two-layer validation** — Kotlin first checks the coherent PC game layout
   (`gta_sa.exe`, `data/gta.dat`, `models/gta3.img`, and `audio/`). The native
   adapter then independently checks the files it currently needs.
4. **Fail-closed mount state** — incomplete local data, failed native mount, or
   failed native validation triggers native unmount. An invalid directory is
   never left presented as a successful native mount.
5. **Test coverage** — JVM tests cover successful mount, missing local data,
   native mount failure, and native validation failure.

## Runtime boundary

The native adapter currently provides safe, read-only filesystem access to a
real app-private path. It is not yet the upstream RenderWare file-system API,
Android Storage Access Framework file-descriptor support, save-game writing,
or upstream CPad integration.

## Verification

The Android CI workflow must run JVM tests and build the ARM64 debug APK. A
successful CI build verifies compilation and tests only; a physical-device
test with a compatible user-owned game folder is still required. The GTA
simulation and RenderWare renderer remain unlinked until their Android
platform/plugin dependencies are ported.
