# Android build and engine source audit

Audit revision: `cb0ab5ab1e33c96093ff6efb60f230fb431a361c`
Target: Android `arm64-v8a`, NDK 27.0.12077973, CMake 3.22.1, SDK 35.
Upstream: `Almamu/sa_modern` at `31319d32a8189b4870c819669834ed42b75c428a`.

## Current build graph

- The Android shared library is `gtasan_native`; its host-side sources cover JNI, Android lifecycle, EGL, render worker, platform services, game-data mounting, input snapshots, clock and graphics configuration.
- The optional upstream Game target collects `src/Game/*.cpp` and `src/Game/*.c`, then removes paths listed by upstream `port/linux/platform-units.cmake`.
- RenderWare is collected from `src/RenderWare/*.c`. The pinned upstream tree currently has no `.cpp` files in that subtree, so this extension is consistent with the inspected tree.
- The renderer target is a manually enumerated GLES2 / RenderQueue / RenderWare MBR source slice. It is not a complete renderer-tree glob.
- Bundled PNG, zlib, JPEG, Ogg and Vorbis sources are built into a separate object target.
- The Android CI explicitly enables both upstream integration options. A normal Gradle build without those environment variables builds only the launcher/diagnostic host.

## Findings

### Confirmed build failure fixed in this revision

The latest failed CI run (run 658) compiled the upstream source and renderer objects, then failed at the final native link because `gtaTranslateShiftKey` referenced `PortWindowIsShiftDown(bool)` with no Android definition. The Android bridge now supplies the declared platform hook and returns false because this host currently exposes touch/virtual-pad input, not desktop keyboard state.

### High-priority architecture risks

1. **Linux platform selection is still used for Android.** The upstream Game and RenderWare objects receive `PLATFORM_LINUX`; the native target also receives it. This selects Linux-oriented code paths in an Android/Bionic build. It is a compatibility bridge, not a clean Android platform port.
2. **Linux platform translation units are linked into the Android library.** The target includes upstream `win32.cpp`, `paths.cpp`, `settings.cpp`, `gl_loader.cpp`, `cdstream_linux.cpp`, and `discord_presence.cpp`. Some are portable POSIX support, but they must each be reviewed for Bionic behavior and Android lifecycle/storage semantics.
3. **Audio is not integrated end-to-end.** The build links `audio_null.cpp` while the app has a separate AAudio output service. The upstream mixer is not yet connected to that service; game audio should not be considered implemented.
4. **Several game features are deliberately null.** The build includes null render/audio/user-track support files in addition to the GLES2 backend slice. Each null implementation needs an explicit feature decision before runtime claims are made.
5. **Linking objects does not establish a playable game runtime.** The app's current lifecycle and render path are host scaffolding. Game startup, data loading, RenderWare device initialization, main-loop ownership, pause/resume, save handling and input mapping still need runtime integration and device validation.

### Build-maintenance risks

- The workflow applies multiple compatibility rewrites directly to the checked-out upstream tree. The libpng ARM64 header is rewritten in several separate steps. This is brittle and makes it harder to identify the single authoritative patch location.
- The workflow includes source-specific regex/string patches. Each patch must be idempotent, verify its exact target, and fail clearly when the pinned upstream source changes.
- CMake uses recursive source globs for Game, RenderWare and third-party libraries, but the GLES2 renderer list is manual. Source inventory changes upstream may silently add files to globbed targets or omit new renderer dependencies.
- The CMake file repeats some include directories. This is harmless but makes target configuration harder to review.
- The project has a Gradle build script and uses a provisioned Gradle 8.11.1 in CI; no Gradle wrapper files are present in the inspected repository tree. Local builds therefore depend on an installed Gradle version.

## Required next checks

1. Confirm CI run for this revision reaches and passes the native link.
2. Replace the remaining Linux-platform coupling with a dedicated Android platform target, retaining only audited portable shared code.
3. Make source inventories explicit and validate required/forbidden platform units at configure time.
4. Consolidate upstream patching into one version-locked, idempotent patch stage with tests.
5. Connect Android touch/gamepad input to upstream pad/control state, and connect the upstream audio mixer to AAudio.
6. Add runtime smoke tests for engine initialization, RenderWare/GLES2 startup, game-data mount, pause/resume, context recreation and clean shutdown.

## Status

This is a build/source integration audit, not a claim that the game is playable. A successful APK build is necessary but does not prove that GTA gameplay starts or runs correctly on a device.
