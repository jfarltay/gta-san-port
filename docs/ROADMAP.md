# Roadmap

## Phase 1 — Android foundation and settings UI
- Fullscreen landscape launcher and game-data import entry points.
- Four graphics presets, resolution and render-scale controls, frame-cap selection, quality toggles.
- Preferences persisted locally.
- Deliverable: installable launcher/settings prototype.

## Phase 2 — Engine evaluation
- Pin an upstream engine revision and review license/build requirements.
- Establish Android NDK ARM64 build and JNI boundary.
- Verify graphics, audio, input and filesystem assumptions.

## Phase 3 — Native runtime and performance
- Port Android lifecycle, rendering, audio, input and storage adapters.
- Connect settings to renderer: resolution, render scale, quality profiles and frame pacing.
- Implement adaptive resolution, texture streaming, shader cache and thermal-aware fallback.
- Test on real 4 GB, 6 GB and 8 GB ARM64 devices with frame-time and memory measurements.

## Phase 4 — Features
- Touch/controller input and save support.
- Mod manager; CLEO, ASI and Mod Loader only after individual APIs and binaries are ported and tested.

## Release gate
A feature is complete only after build, physical-device test and documented QA. A selectable FPS cap is not a guarantee that the device can achieve it. CI success alone does not certify gameplay.
