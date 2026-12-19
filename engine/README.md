# Native engine integration

No game engine source or proprietary game data is included yet.

Next:
1. Evaluate and pin a compatible upstream engine commit.
2. Add Android NDK and CMake toolchain for ARM64.
3. Implement lifecycle, input, audio, graphics surface and storage adapters.
4. Add a documented JNI bridge.
5. Run native smoke tests before enabling Play.

[sa_modern](https://github.com/Almamu/sa_modern) is a candidate only. Linux ARM64 support does not itself establish Android compatibility. Preserve upstream GPL-3.0 obligations if integrated.
