# Roadmap

## Phase 1 — Android foundation
- Launcher, import UX, validation and continuous integration.
- Deliverable: installable launcher prototype.

## Phase 2 — Engine evaluation
- Pin an upstream engine revision and review license/build requirements.
- Establish Android NDK ARM64 build and JNI boundary.
- Verify graphics, audio, input and filesystem assumptions.

## Phase 3 — Native runtime
- Port Android lifecycle, rendering, audio, input and storage adapters.
- Test on real 4 GB and 8 GB ARM64 devices.
- Add crash diagnostics and reproducible performance benchmarks.

## Phase 4 — Features
- Device-aware graphics presets and render scale.
- Frame caps 30/45/60/90/120/device maximum where supported.
- Touch/controller input, save support and mod manager.
- CLEO, ASI and Mod Loader only after individual APIs and binaries are ported and tested.

## Release gate
A feature is complete only after build, physical-device test and documented QA. CI success alone does not certify gameplay.
