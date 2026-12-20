# sa_modern upstream source lock

This project uses the upstream source as a pinned build input; it is not copied wholesale into this repository.

- Upstream: https://github.com/Almamu/sa_modern
- Pinned commit: `31319d32a8189b4870c819669834ed42b75c428a`
- License: GPL-3.0 (retain upstream notices and comply with source/distribution obligations)
- Required Git submodules (must be fetched recursively at the pinned commit):
  - `scm/compiler` — https://github.com/Almamu/sa_script_compiler.git
  - `scm/sources` — https://github.com/Almamu/sa_scm_sources.git
  - `datafiles/sources` — https://github.com/Almamu/sa_data_files.git
  - `thirdparty/gtasamf` — https://github.com/Almamu/gtasa-multiplatform-modding.git

## Why the ZIP is not copied into the app

The supplied ZIP contains the upstream source tree but does not preserve Git submodule gitlink revisions. A plain archive therefore cannot provide a reproducible, complete dependency checkout. CI should fetch the pinned commit with:

```sh
git clone --no-checkout https://github.com/Almamu/sa_modern.git .build/sa_modern
git -C .build/sa_modern checkout --detach 31319d32a8189b4870c819669834ed42b75c428a
git -C .build/sa_modern submodule update --init --recursive
```

Do not place proprietary GTA game data or executables in this repository. The game data importer remains the route for the user's own local game files.

## Android status

The upstream Linux ARM64 target is not an Android target. Do not compile the Linux port as if it were Android. The Android NDK port still needs platform-specific CMake source selection and adapters for Android lifecycle, EGL, input, audio, and storage. The current app's diagnostic renderer is not gameplay.
