# Roadmap

## Phase 1 — Android foundation
- Android app, project structure, import flow, baseline validation and CI.
- Deliverable: installable launcher prototype.

## Phase 2 — Engine evaluation
- Pin an exact upstream engine revision and review its license, build system and Android portability.
- Establish an ARM64 NDK build and a minimal JNI boundary.
- Confirm graphics backend, audio backend, input and filesystem assumptions.

## Phase 3 — Native runtime
- Port platform services, lifecycle, input, audio and rendering.
- Test on real ARM64 phones at 4 GB and 8 GB RAM.
- Add crash reporting in debug builds and reproducible performance benchmarks.

## Phase 4 — Features
- Graphics presets and render scale with device-safe limits.
- Frame-rate caps: 30, 45, 60, 90, 120 and device-supported maximum.
- Touch controls, controller support, save handling and mod management.
- CLEO / ASI / Mod Loader only after each API and plugin is ported and security-reviewed.

## Release gate
A feature is not marked complete until it builds, runs on a physical device, and passes documented tests. A successful CI build alone is not proof of smooth gameplay.
