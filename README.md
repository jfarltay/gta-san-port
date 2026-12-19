# GTA SAN — Android Port

ARM64 Android launcher and native-port project for user-supplied GTA San Andreas PC game data.

**Status: bootstrap prototype, not yet playable.** The app foundation, secure ZIP extraction, basic game-data validation and CI are being added first. A native runtime still needs integration and physical-device testing.

## Goals
- Android ARM64, targeting 4–8 GB RAM devices.
- Import an extracted game folder or ZIP using Android's Storage Access Framework.
- Validate the classic PC 1.0 data layout.
- Device-aware graphics, render scale and frame-rate controls.
- Custom GTA SAN launcher and icon.
- Mod architecture; CLEO / ASI / Mod Loader support only after Android compatibility work.

## Game files and licensing
No Rockstar game assets or executable files are included. Supply game data you are legally entitled to use. Structural validation does not prove ownership or guarantee compatibility.

[sa_modern](https://github.com/Almamu/sa_modern) is being evaluated as a possible engine foundation. It is not integrated yet; Linux ARM64 support does not automatically provide Android support. Preserve its GPL-3.0 terms if later integrated.

## Build
Requires JDK 17+ and Android SDK 35:
`gradle :app:assembleDebug`
GitHub Actions builds a debug launcher APK. A successful build does not mean the game runtime is ready.

See docs/ROADMAP.md, docs/ARCHITECTURE.md and docs/TESTING.md.
