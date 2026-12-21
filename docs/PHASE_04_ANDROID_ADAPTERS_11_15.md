# Android adapter integration — steps 11–15

This batch adds the first reusable Android-facing adapters around the existing
host and game-data boundary. It does not claim that the upstream GTA simulation
or RenderWare runtime has been linked.

## Step 11 — Safe game-data path resolution

- Added `android_game_files::resolve`.
- Accepts only relative paths below the mounted game-data root.
- Rejects absolute paths, empty/dot/traversal components, NUL bytes, and drive
  separators.
- Resolves canonical paths and rejects symlinks that escape the mounted root.

## Step 12 — Read-only game file access

- Added regular-file existence and size queries.
- Added read-only file descriptor access with close-on-exec.
- Added deterministic directory enumeration.
- Required `data/gta.dat` and `models/gta3.img` validation now uses the adapter.

The adapter expects a filesystem path the app process can read. Android Storage
Access Framework content URIs are not filesystem paths; SAF support still needs
a Java ContentResolver/PFD bridge before selecting arbitrary external folders.

## Step 13 — Android input translation

- Added a stable input-frame structure for movement, look axes, touch buttons,
  and keyboard state.
- Maps the Android W/A/S/D key codes to normalized movement axes.
- Preserves the current touch/gamepad bitmask and exposes jump/action/run and
  secondary button flags to a future game-pad bridge.

This is an input translation seam, not yet the upstream game's CPad integration.

## Step 14 — Runtime frame-boundary capture

- The render worker's existing frame callback now captures the adapted input
  snapshot.
- The latest snapshot is exposed through a mutex-protected getter.
- Host lifecycle remains explicit; no fake GTA simulation tick is introduced.

## Step 15 — Validation

- Expanded native service tests for input mapping, file size/read, directory
  listing, traversal rejection, symlink escape rejection, and directory-read
  rejection.
- Added both adapters to the Android shared-library CMake target.
- The upstream Game/RenderWare object targets remain compile-validation only.
  Their platform/plugin dependencies still prevent safe final linkage.

## Remaining work before GTA can boot

1. Implement Android RenderWare platform and plugin registration.
2. Replace upstream Linux file, input, audio, movie, and platform services with
   Android implementations.
3. Initialize upstream in its required order: platform/memory setup, RenderWare
   plugins, renderer, game initialization, then per-frame Process/RenderScene.
4. Link the upstream objects and validate startup with a compatible,
   user-supplied game-data set on a physical Android device.

No proprietary game executable or assets are included.
