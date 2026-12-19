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
