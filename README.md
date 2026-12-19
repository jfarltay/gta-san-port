# GTA SAN — Android Port

ARM64 Android port project for user-supplied GTA San Andreas PC game data, targeting lower and mid-range devices with 4–8 GB RAM.

**Status: launcher + first ARM64 JNI/CMake bootstrap; not playable yet.** The app stores graphics preferences locally and presents four presets. It now builds a minimal ARM64 native shared library and calls it through JNI as an integration probe. This is not the GTA game engine: it draws no game frames and the graphics settings are not connected to a renderer.

## Graphics controls in the launcher
- Four presets with the intended trade-off: Very Low prioritizes smoothness at low resolution; Low uses low resolution with normal smoothness; Medium balances medium resolution and smoothness; High prioritizes image quality while keeping a medium smoothness target.
- Output resolution choices from 640×360 through 3840×2160, plus device-native.
- Render scale from 0.50× to 2.00×.
- Frame-cap choices from 10 through 600 FPS and device maximum.
- Texture quality, view distance, anti-aliasing, shadows, reflections and post-processing toggles.
- Frame pacing, dynamic resolution and texture streaming preferences.

**Important:** selecting a high FPS cap does not make the device render at that rate. Actual FPS is limited by the renderer, CPU/GPU, thermal state, display refresh rate and game workload. Values above supported hardware refresh/render rates are only requested caps, not performance promises.

## Low-resolution render-path prototype

The OpenGL ES diagnostic scene now renders into an off-screen 360-pixel-high framebuffer (width follows the device aspect ratio, bounded to 320–960 pixels), then linearly upscales that texture across the full device surface. This verifies the low-resolution-to-fullscreen render path only. It is not yet connected to the launcher resolution/render-scale preferences and does not represent GTA gameplay.

## Planned optimization work
Frame pacing, dynamic resolution, texture streaming, shader caching, asset budgets, thermal-aware quality adjustment and repeatable 4 GB / 6 GB / 8 GB device benchmarks. Preset FPS values are targets only and will be clamped to what the display and renderer can actually sustain. These require native engine implementation and real-device validation; launcher preferences alone do not improve game performance.

## Game files and licensing
No Rockstar game assets or executable files are included. Supply game data you are legally entitled to use. Structural validation does not prove ownership or guarantee compatibility.

[sa_modern](https://github.com/Almamu/sa_modern) is being evaluated as a possible engine foundation. It is not integrated yet; Linux ARM64 support does not automatically provide Android support. Preserve its GPL-3.0 terms if later integrated.

## Build
Requires JDK 17+ and Android SDK 35:
`gradle :app:assembleDebug`

A successful build creates an installable launcher prototype, not a playable GTA runtime.
