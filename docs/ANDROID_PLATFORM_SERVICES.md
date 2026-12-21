# Android platform services

This layer is an Android-native service foundation for the future sa_modern adapter.
It deliberately does not pretend that the upstream game runtime is already linked.

## Implemented in this port

- App-private files and cache roots initialized from Android `filesDir` and `cacheDir`.
- A stable app-private `game-data` root helper and guarded relative-path construction.
- Directory creation and file-existence checks using Android/POSIX filesystem calls.
- Monotonic time from `CLOCK_MONOTONIC`.
- Android logcat information and error logging.
- An AAudio float-PCM output stream with a bounded, non-blocking stereo ring buffer.
- JNI lifecycle entry points, called by `GameRenderActivity`.
- Existing Android surface/EGL lifecycle, touch/gamepad/gyro input, fixed-step clock, and graphics settings remain in their existing platform modules.

## Important integration boundary

The AAudio stream is a usable output backend interface, but sa_modern's upstream audio mixer/callbacks have not yet been adapted to feed it. Likewise, the new filesystem helpers are not yet substituted for every upstream Linux file/path call. Those substitutions require auditing and mapping the upstream platform interfaces rather than compiling Linux platform units into Android.

The current `engine_runtime` remains a host lifecycle/input scaffold. The diagnostic GLES scene is not GTA gameplay. No claim of playable-game status should be made until the upstream game and RenderWare objects are linked with Android replacements for all required platform symbols and the game is validated on a device.

## Build requirements

- Android NDK with AAudio headers/library (the app's minimum SDK is 26).
- Android SDK 35 and CMake 3.22.1.
- ARM64 `arm64-v8a`.

## Next engine integration work

1. Map upstream filesystem, user-data, logging, clock, and audio interfaces to this service layer.
2. Replace Linux window/input/audio/movie implementations with Android adapters.
3. Resolve native plugin and RenderWare platform symbols.
4. Link the upstream runtime, then validate data loading, audio, controls, save paths, pause/resume, and context recreation on-device.
