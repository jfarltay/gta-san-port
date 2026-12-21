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


## Phase 6 — Android input frame bridge

The Android virtual stick, touch buttons, keyboard, motion sensor, and external
gamepad already feed the native input accumulator. Phase 6 makes the normalized
input frame observable across JNI after the render worker consumes it:

- Exposes move/look axes and action flags through
  `NativeEngine.getGameInputSnapshot()`.
- Displays the consumed frame in the render activity diagnostics so input
  delivery can be checked on a physical device.
- Clears native input and the last consumed frame on surface loss and runtime
  shutdown to prevent stale controls from remaining active after lifecycle
  changes.
- Extends the runtime contract test to verify the JNI declaration, native
  implementation, diagnostics consumer, and reset behavior.

This is an Android-to-native **input adapter bridge**, not yet a connection to
the upstream game's `CPad` implementation. The GTA simulation is still not
linked or playable. The snapshot is intended for integration validation and
for the next platform-adapter stage.
