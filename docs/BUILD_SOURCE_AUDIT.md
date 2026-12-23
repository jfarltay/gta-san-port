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


## Second-pass runtime and platform-boundary audit

The source-level review also inspected the Android host, JNI entry points, render worker, input service, and AAudio service.

### Confirmed: the current render loop is a host diagnostic, not GTA rendering

- `android_render_worker.cpp` compiles a small GLES2 shader program and submits hard-coded vertices for a rotating pyramid. It does not call a RenderWare camera/world render path or the upstream game's frame/render entry point.
- `engine_runtime.cpp` advances a clock, reads the Android input snapshot, and counts fixed-step ticks. Its own comment says the upstream game tick is not connected.
- `NativeEngine.mountGameData()` reaches `game_data_mount::mount()`; it records/validates the selected game-data directory but does not invoke the upstream game initialization or asset-loading pipeline.
- `NativeEngine.onTouch(action, x, y)` currently drops all three arguments in JNI and only increments a touch counter. Virtual-pad input is stored in the host snapshot, but it is not translated into the upstream `CPad` / `RsInputDevice` state.
- The current lifecycle therefore proves that an Android surface, EGL context, host render loop, and data-directory selection can operate. It does not prove GTA gameplay startup, world rendering, animation, collision, mission logic, or save/load integration.

### Confirmed: Android services are not yet adapters for the upstream engine

- The AAudio implementation owns a ring buffer and output stream, but the linked upstream target still includes `port/linux/stubs/audio_null.cpp`. No verified call path from the upstream CAE mixer into `android_platform::write_audio()` was found in the inspected sources.
- The Android input service is a host-side snapshot. The upstream input compatibility unit contains neutral/false fallback implementations for desktop mouse and pad APIs. Those are link compatibility fallbacks, not functional Android controller support.
- `android_upstream_bridge.cpp` supplies EGL/window hooks and Android user-directory paths, but several desktop-oriented hooks are no-ops (title, keep-alive, screenshot request, mouse warp). These must be classified as intentionally unsupported or implemented before the corresponding engine features are enabled.
- The build still compiles selected Linux platform translation units and defines `PLATFORM_LINUX` for Android. This is a temporary compatibility configuration; it must not be described as a native Android platform port.

### Build configuration and reproducibility

- CI sets `GTASAN_BUILD_UPSTREAM_RENDERER_SLICE=1` and `GTASAN_BUILD_UPSTREAM_GAME_CORE=1` for the APK build. The Gradle project only passes the CMake enable flags when those environment variables are set. A local `gradle :app:assembleDebug` without them compiles the Android host shell, not the upstream Game/RenderWare/GLES2 integration.
- No Gradle wrapper files are present in the repository tree. CI installs Gradle 8.11.1 explicitly; local builds need a compatible Gradle installation.
- The workflow performs multiple overlapping edits to the staged upstream source, including repeated rewrites of the libpng compatibility header. This should be consolidated into one patch script and verified by an idempotence test.
- The upstream game source list and RenderWare source list are recursive globs. The renderer source list is hand-maintained. The build should emit a machine-readable source manifest and compare the selected source list against an allowlist so upstream changes cannot silently alter the Android target.
- `PLATFORM_LINUX` is applied to the game, RenderWare and native host targets. This allows compilation against the Linux-oriented source layer but may select incorrect OS behavior at runtime. Replace this with a dedicated `PLATFORM_ANDROID` contract and narrowly scoped shared-platform compatibility headers; do not globally alias Android as Linux.

### Verification status at this audit pass

The Android unit tests and source-staging checks passed in workflow run 660. The native build step was still running when this second-pass audit was written; its final result and artifact availability must be checked separately. No APK success or playable-game claim is made here.

### Recommended order of engineering work

1. Complete the current full upstream native build and inspect the final linker output; do not mask unresolved symbols with empty stubs.
2. Add a dedicated Android platform contract and remove the broad `PLATFORM_LINUX` assumption in controlled source groups.
3. Replace the diagnostic pyramid loop with a real RenderWare/GLES2 bootstrap, including engine init, camera/world setup, frame tick, render, and shutdown.
4. Implement Android input translation into the upstream pad/input structures and test touch plus gamepad paths.
5. Connect the upstream audio mixer to the AAudio ring buffer with explicit format, thread-safety, underrun, pause/resume, and shutdown handling.
6. Add runtime tests for game-data validation, RenderWare device creation, EGL context loss/recreation, app pause/resume, clean shutdown, and a first in-game scene.
7. Only after those checks pass, describe the APK as an integrated playable port.
