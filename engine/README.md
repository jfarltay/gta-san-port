# Native engine integration

The selected upstream engine is [sa_modern](https://github.com/Almamu/sa_modern), pinned at commit
`31319d32a8189b4870c819669834ed42b75c428a`. The exact source pin, required submodules, and reproducible checkout
commands are recorded in [UPSTREAM_LOCK.md](UPSTREAM_LOCK.md).

The supplied ZIP was inspected. It contains the source tree, but a ZIP archive does not preserve the Git submodule
gitlink revisions. For reproducible integration, fetch the pinned Git commit and initialize its submodules rather
than copying the archive into the Android app.

## Remaining Android port work

1. Build an Android NDK/CMake target for ARM64 (the upstream Linux ARM64 target is not Android).
2. Select and adapt the shared game and RenderWare sources for Android.
3. Implement Android lifecycle, EGL, input, audio, and storage adapters.
4. Connect the engine through the app's JNI bridge.
5. Run native build and runtime smoke tests before enabling gameplay.

No proprietary GTA game data or executables belong in this repository. The game data importer is for the user's
own local game files. The current diagnostic renderer is not playable GTA gameplay.

Preserve upstream GPL-3.0 notices and comply with its source/distribution obligations when distributing a derived
build.
