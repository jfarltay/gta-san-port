# Native engine bring-up — phase 1

## What this phase delivers
- Android Gradle external-native-build configuration using CMake 3.22.1.
- First ARM64-only ABI target: `arm64-v8a`.
- A minimal C++ shared library and Kotlin/JNI boundary.
- A native status probe that confirms the shared library can load in the Android app.

This is a bootstrap bridge, **not** a port of GTA San Andreas. It draws no game frames, loads no PC assets, and does not improve FPS yet.

## Engine candidate review
The project is evaluating [Almamu/sa_modern](https://github.com/Almamu/sa_modern), a GPL-3.0 C++ modernization of GTA San Andreas PC 1.0. Its documented platforms include Windows, Linux (including AArch64) and macOS, but its published build matrix does not currently list Android. Linux AArch64 is not interchangeable with Android ARM64: Android needs an NDK toolchain, Android-compatible platform/audio/input/window adapters, and Android packaging.

The upstream repository also uses git submodules. Any integration must pin exact revisions and include all required submodules; a shallow copy of the top-level repository is not a complete engine checkout.

## Android lifecycle handshake — phase 2

The JNI bridge now receives Activity resume/pause and OpenGL context-ready notifications. Its status probe reports app state, GL readiness, surface dimensions and lifecycle event count. This verifies Android lifecycle signals reach native code; it does not create or run the GTA engine. The GL-ready flag is now cleared on Activity pause, so the native status does not keep reporting a usable GL context while the app is backgrounded. A resumed Activity becomes GL-ready again only after GLSurfaceView reports a newly created context.

## Next technical gates
1. Build and load this JNI bootstrap in CI.
2. Bring in upstream source as a pinned submodule or reviewed vendored source, including its license and notices.
3. Add an Android platform host contract for lifecycle, surface, input, audio and user-data services; do not compile Linux platform units for Android.
4. Audit Linux platform dependencies and replace them with Android NDK equivalents.
5. Build an Android ARM64 native library.
6. Implement Android lifecycle, surface, input, audio and user-data paths.
7. Only then connect graphics presets to actual renderer settings and benchmark on physical 4 GB / 6 GB / 8 GB devices.

## Performance policy
Do not claim a profile improves gameplay until renderer-side settings are implemented and measured. Record average FPS, 1% low, frame-time variance, memory use and thermal behavior. A frame-cap value is only a requested ceiling and must be clamped to the display and sustainable runtime.

## Android native surface bridge — phase 3

The JNI bootstrap receives the GLSurfaceView Surface through `ANativeWindow_fromSurface`, retains/releases the native window safely, and records its pixel dimensions. CMake links the Android `android` and `log` system libraries. This establishes an Android surface hand-off for future engine integration; the diagnostic OpenGL renderer still owns drawing, and the GTA engine is not yet connected.

## Pause-safe native host — phase 4

Activity pause now clears the native virtual joystick axes and button mask, marks the GL context unavailable, and releases the retained `ANativeWindow` while holding the same mutex used by surface replacement. This prevents stale held controls and avoids keeping a native window reference after the render Activity is backgrounded. The Kotlin Activity delegates pause cleanup to the native lifecycle method; surface destruction may still safely call `setSurface(null)` afterward. This is lifecycle hardening only, not gameplay or engine integration.


## Android host contract — phase 5

The JNI glue has been separated from the Android host-state implementation. The host contract now owns native-window reference replacement/release, surface dimensions, lifecycle state, GL-context readiness, touch telemetry and virtual-input state. JNI functions only translate Java calls into host API calls. The interface is deliberately engine-neutral so a future Android renderer/audio/input adapter can consume it without depending on JNI symbols.

This is still a host adapter scaffold: no upstream GTA engine source is linked, no game assets are loaded, and the status string explicitly reports that the engine is not integrated.


## Android renderer source mapping — phase 6

The pinned upstream Linux CMake renderer block has now been inspected in
detail. Its GL ES 2 path is made from the RWMBR MBR driver, render queue
dispatch, the `rq/es2` backend, `gl2toes2`, RWMBR world/Im3D and skin2/matfx
pipelines, renderer glue, and the game's custom pipeline units. The exact
source families and the distinction between the generic renderer target and
the GL ES 2 backend target are recorded in
`docs/ANDROID_ENGINE_SOURCE_INVENTORY.md`.

Android will reuse the GLES2 renderer path, but not the Linux SDL2 window
owner. The Android EGL context and `ANativeWindow` lifecycle must be supplied
by the existing Android host boundary. No renderer translation unit has yet
been added to the Android library, and no NDK renderer compile is claimed.

Next gates:
1. Audit the exact renderer source families for Android-incompatible headers,
   symbols, and compile definitions.
2. Add the minimum Android EGL/GLES context adapter required by the audited
   glue layer.
3. Introduce a separate opt-in CMake object target for the audited renderer
   source list, preserving the current bootstrap target when the option is off.
4. Enable it in CI only when the pinned engine checkout and required
   submodules are present, then fix compile failures from actual NDK output.

## Android EGL adapter contract audit — phase 7

The pinned GLES2 renderer glue calls a platform window contract rather than
SDL directly. The required Android boundary is now documented in
`docs/ANDROID_EGL_ADAPTER_AUDIT.md`: EGL context creation, per-thread
make-current/unbind, drawable pixel size, GL procedure lookup, swap/present,
refresh-rate reporting and actionable EGL errors.

The audit also confirms an important threading constraint: the renderer
transfers its GL context to the render-queue thread. Android pause/surface
replacement must therefore synchronize renderer work before EGL surface or
context teardown. The current JNI host only tracks lifecycle and
`ANativeWindow`; it does not yet own EGL or initialize GLAD.

Next gate: implement this EGL adapter against the verified upstream loader
and Android lifecycle contract, then compile it with the NDK before adding
the upstream renderer source list. No renderer source compile or gameplay is
claimed in this phase.


## Dedicated Android EGL render worker — phase 8

The render Activity now uses a plain Android SurfaceView instead of GLSurfaceView, removing the Java-managed EGL context from the game surface. A dedicated native worker thread owns the EGL context from creation through destruction. It polls the host's resume state and surface-generation counter, recreates EGL after surface replacement, and tears it down on pause or worker shutdown on the same owner thread. The JNI lifecycle bridge starts and stops that worker, and CMake includes the worker source.

The worker currently clears the GLES2 framebuffer to a diagnostic background and presents it; this validates the native EGL ownership path only. It is not the GTA renderer, and no gameplay, game asset loading, or upstream renderer integration is claimed. The previous Java diagnostic LosSantosGLView source remains in the project but is no longer attached by GameRenderActivity.

The next gate is to verify the Android NDK build and lifecycle behavior on CI, then add a small native GLES2 diagnostic scene and runtime error reporting before attempting to compile the pinned upstream renderer units.


## Native GLES2 diagnostic scene — phase 9

The native EGL worker now compiles and links a minimal GLES2 shader program and draws a continuously rotating, colored 3D pyramid with depth testing. Shader compilation and program-link failures are sent to Android logcat under the GTASAN_Render tag. GPU objects are deleted while the EGL context is still current, including on pause, surface replacement and swap failure. The Activity status label now identifies this as a GLES2 3D diagnostic scene.

This scene is a renderer bring-up test only. It does not contain GTA San Andreas geometry, textures, RenderWare pipelines, game logic, or loaded game data. The next gate is to verify NDK CI and then start compiling a narrowly selected, pinned upstream GLES2 renderer unit behind an opt-in CMake target.

## First upstream GLES2 compile gate — phase 10

The first audited upstream renderer translation unit is
`port/linux/renderer/RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp` from the
pinned `sa_modern` revision. It is a narrow shader-source builder rather
than the full GLES2 backend, and its include dependencies are documented in
`docs/ANDROID_RENDERER_FIRST_SLICE.md`.

Android CMake now exposes an opt-in object target,
`gtasan_upstream_es2_shader_builder`, controlled by
`GTASAN_ENABLE_UPSTREAM_RENDERER_SLICE` and
`GTASAN_SA_MODERN_ROOT`. The option defaults off and the object is not
linked into `gtasan_native`, preserving the working JNI/EGL diagnostic
bootstrap.

The current Android CI does not check out the pinned upstream source tree, so
a normal CI success only verifies that the opt-in gate leaves the bootstrap
build intact. It does not yet prove that the upstream translation unit
compiles. The next gate is a dedicated CI checkout of the exact locked source
revision and an NDK compile with the option enabled.


## GL2 compatibility compile expansion — phase 11

The opt-in upstream renderer object target now also compiles four selected
GL2 compatibility translation units from the pinned source:
`EmuMisc.cpp`, `EmuTextureUsage.cpp`, `EmuMatrices.cpp`, and
`EmuRenderState.cpp`. Their source-specific compile options follow the
upstream renderer's C++11 mode. This is a compile-only expansion; the objects
are not linked into the app and do not initialize the game renderer.

The Android CI SDK installation now retries up to three times after a failed
download/extraction and removes a partially extracted pinned NDK directory
before retrying. This addresses transient SDK archive failures without
changing the pinned NDK version.

Next gate: obtain a fresh CI result for both changes, resolve any actual NDK
compiler diagnostics, and then audit the MBR driver and remaining GL2
compatibility units before attempting runtime integration. The app remains a
diagnostic host and is not yet playable.


## Expanded GL2 compatibility coverage — phase 12

The opt-in NDK compile slice now includes four additional pinned GL2
compatibility translation units: `EmuBufferReading.cpp`,
`EmuImmRendering.cpp`, `EmuLighting.cpp`, and `ImplState.cpp`.
Together with the previous four units, this broadens coverage of fixed-function
emulation, immediate-mode submission, lighting state, and buffer readback.
All eight units use the upstream C++11 translation-unit mode.

The new files remain in the compile-only object target. No renderer objects
are linked into the app, and this does not establish runtime readiness.
CI must verify the NDK compile before the next source family is added.


## Shader and skinning compatibility expansion — phase 13

The opt-in upstream compile-only target now adds four more pinned GL2 compatibility translation units: `EmuCustomShader.cpp`, `EmuDebug.cpp`, `ImplInternal.cpp`, and `ImplSkinning.cpp`. These extend compile coverage to custom shader state, debug switches, internal shutdown hooks, and skin-matrix storage. They use the same upstream C++11 translation-unit settings as the other GL2 compatibility files.

This remains compile-only coverage: none of these object files is linked into the Android app, and the GTA game engine is still not running. CI must confirm the expanded NDK compile before proceeding to the larger GL2 implementation units.


## Vertex arrays and environment pipeline compile expansion — phase 14

The pinned compile-only GL2 compatibility slice now includes three additional translation units: `ImplArrays.cpp`, `ImplEnvMap.cpp`, and `ImplPCPipes.cpp`. These extend source coverage to stored vertex/index arrays and draw submission, environment-map and fog state, and PC-specific environment/specular pipeline constants. The units remain in the opt-in object target and use the upstream C++11 compile mode.

This is not runtime integration. The renderer object target is still not linked into `gtasan_native`; the native app continues to run only its GLES2 diagnostic scene. The Android CI compile result is the next acceptance gate, after which the remaining shader implementation and render-target units can be audited individually.


## Render-target and shader implementation compile expansion — phase 15

The pinned opt-in GL2 compatibility compile slice now includes four additional upstream translation units: `EmuRenderTarget.cpp`, `ImplDebugging.cpp`, `ImplShader.cpp`, and `ImplShaderCache.cpp`. This extends compile coverage to render-target emulation, debug implementation hooks, shader implementation, and shader-cache implementation. They use the same upstream C++11 translation-unit compile settings as the other GL2 compatibility sources.

The expanded source set remains compile-only and is not linked into `gtasan_native`. The next acceptance gate is the Android NDK CI result for these four units. Even if the build succeeds, this does not mean the GTA engine is linked or playable; renderer driver, pipeline, runtime dependencies, and Android-specific engine integration remain outstanding.


## MBR driver and world pipeline compile expansion — phase 16

The opt-in Android NDK compile-only target now includes the pinned MBR GLES2 driver family (fourteen translation units), the world and Im3D GLES2 pipeline units (five translation units), and the skin2/matfx plugin units (three translation units). The new source paths are checked at CMake configure time and use the upstream renderer's C++11 compile mode. This extends coverage beyond the render queue and GL2 compatibility layer into the driver, world submission, skinning, and material-effect source families.

These sources are still built as an object-library compile gate only. They are not linked into `gtasan_native`, and this does not mean the GTA game starts or is playable. Android platform glue, renderer runtime dependencies, and the remaining engine source/link integration are still outstanding; the Android CI NDK result is the acceptance gate for this expansion.


## Android engine runtime boundary — phase 17

Added `engine_runtime.h/.cpp` as a dedicated Android-facing lifecycle contract with explicit host-ready, surface-ready, surface-lost, and stopped states. The native render worker now notifies this boundary when EGL is created, recreated, lost, and shut down, and forwards validated frame delta times. Native diagnostics expose the runtime boundary state.

This is the first runtime integration seam, not the upstream game engine itself. It deliberately contains no game simulation, asset loading, RenderWare initialization, audio, or player input mapping. The app remains a diagnostic renderer and reports `engine=not-linked`. The next work must port the upstream platform services and call the actual game initialization/tick/render/shutdown entry points only after their dependencies and ownership are verified.


## Android engine services and game-data handoff — phase 18

This batch adds a first set of Android-facing services behind the engine boundary:

1. A game-data mount service accepts only an existing directory, resolves it to a canonical path, bounds path length, and exposes mounted/unmounted state.
2. JNI now mounts the app-private imported `filesDir/game-data` directory when the render Activity opens and can explicitly unmount it.
3. The Kotlin native API declares the mount and unmount calls.
4. Native host diagnostics report game-data mount state separately from engine linkage.
5. A thread-safe input snapshot service stores normalized joystick axes, a masked button state, and an update sequence.
6. Invalid non-finite input is rejected to neutral values; pause and runtime startup/shutdown reset input.
7. A bounded 30 Hz fixed-step clock clamps long frame gaps, limits catch-up work, and reports interpolation.
8. The runtime boundary advances that clock and counts fixed simulation ticks; no gameplay update is called yet.
9. A graphics configuration service sanitizes output dimensions, frame cap, and render scale.
10. The render worker consumes the configured FPS cap. Resolution and render-scale values are transported and range-checked but intentionally await an offscreen framebuffer/upscale path; merely shrinking the viewport would incorrectly draw into a corner rather than scale the image.
11. The render Activity forwards saved resolution, scale, FPS, shadow and reflection preferences to native code.
12. Native C++ host-side tests exercise input bounds, NaN handling, reset behavior, graphics setting bounds, fixed-step timing, and game-data mount/unmount.
13. Android CI now runs these native service tests in addition to the runtime-boundary checks.

The remaining settings for shadows/reflections are stored and transported but are not implemented by the diagnostic scene. Likewise, mounting the directory does not yet mean upstream asset archives are being parsed: the current upstream renderer source slice is still an opt-in compile-only object target and is not linked into the app. The app still draws the diagnostic pyramid. This phase establishes platform services and verified data handoff, not a playable GTA engine.
