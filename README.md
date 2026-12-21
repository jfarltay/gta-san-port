# GTA SAN — Android Port

ARM64 Android port project for user-supplied GTA San Andreas PC game data, targeting lower and mid-range devices with 4–8 GB RAM.

**Status: Android launcher and diagnostic renderer; not playable yet.** The app builds an ARM64 JNI/CMake library, forwards Activity and OpenGL lifecycle state to native code, and includes virtual touch controls. The renderer is still a diagnostic scene, not the GTA game engine; virtual input is telemetry only and is not connected to player movement. A native engine-runtime lifecycle boundary, game-data directory mount, bounded input snapshots, fixed-step clock, and graphics configuration handoff are now wired to the Android host. The upstream gameplay implementation is still not linked; the app remains a diagnostic renderer and reports `not-linked` until the real engine is ported and linked.

## Graphics controls in the launcher
- Four presets with the intended trade-off: Very Low prioritizes smoothness at low resolution; Low uses low resolution with normal smoothness; Medium balances medium resolution and smoothness; High prioritizes image quality while keeping a medium smoothness target.
- Output resolution choices from 426×240 through 3840×2160, plus device-native.
- Render scale from 0.50× to 2.00×.
- Frame-cap choices from 10 through 600 FPS and device maximum.
- Texture quality, view distance, anti-aliasing, shadows, reflections and post-processing toggles.
- Frame pacing, dynamic resolution and texture streaming preferences.

**Important:** selecting a high FPS cap does not make the device render at that rate. Actual FPS is limited by the renderer, CPU/GPU, thermal state, display refresh rate and game workload. Values above supported hardware refresh/render rates are only requested caps, not performance promises.

## Low-resolution render-path prototype

The OpenGL ES diagnostic scene renders into an off-screen framebuffer using the selected internal resolution and render scale, then linearly upscales that texture across the full device surface. Optional CPU-side frame pacing and adaptive render scaling are wired to launcher preferences. These verify rendering infrastructure only; they do not represent GTA gameplay or guarantee a target FPS.

## Planned optimization work
Frame pacing, dynamic resolution, texture streaming, shader caching, asset budgets, thermal-aware quality adjustment and repeatable 4 GB / 6 GB / 8 GB device benchmarks. Preset FPS values are targets only and will be clamped to what the display and renderer can actually sustain. These require native engine implementation and real-device validation; launcher preferences alone do not improve game performance.

## Android platform services

The Android host now includes app-private filesystem/path helpers, monotonic time, logcat logging, and a bounded AAudio PCM output service, initialized through JNI from the render activity. These are platform-adapter foundations; the upstream game filesystem and audio mixer are not yet wired to them. See [docs/ANDROID_PLATFORM_SERVICES.md](docs/ANDROID_PLATFORM_SERVICES.md). The app is still a diagnostic renderer, not a playable GTA runtime.

## Game files and licensing
No Rockstar game assets or executable files are included. Supply game data you are legally entitled to use. Structural validation does not prove ownership or guarantee compatibility.

[sa_modern](https://github.com/Almamu/sa_modern) has been reviewed as a possible engine foundation. The audit is recorded in [docs/SA_MODERN_ANDROID_AUDIT.md](docs/SA_MODERN_ANDROID_AUDIT.md). It is not integrated yet: Linux ARM64 support does not automatically provide Android support. Preserve its GPL-3.0 terms if later integrated.

## Build
Requires JDK 17+ and Android SDK 35:
`gradle :app:assembleDebug`

A successful build creates an installable launcher prototype, not a playable GTA runtime.
