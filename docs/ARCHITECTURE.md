# Architecture

- **app/**: Android launcher, SAF import and settings UI.
- **GameInstaller**: archive extraction and staging; extracted data remains app-private.
- **GameValidator**: structural checks only. It does not verify a specific executable revision or guarantee compatibility.
- **engine/**: future native engine integration (NDK/CMake/JNI).
- **performance/**: future device profiles, frame pacing and telemetry.
- **mod-support/**: future mod manifest, compatibility metadata and safe enable/disable workflow.

## Engine candidate
[sa_modern](https://github.com/Almamu/sa_modern) is a candidate, not yet integrated. Its Linux ARM64 support does not by itself mean Android support. Android-specific platform, graphics, audio, input and lifecycle work is required. Preserve upstream GPL-3.0 terms if code is integrated.
