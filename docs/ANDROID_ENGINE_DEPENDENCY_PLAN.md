# Android engine dependency and port plan

Audit date: 2026-12-20

## Scope

This document turns the upstream `Almamu/sa_modern` Linux build into an Android-specific integration plan. It is a planning and source-audit milestone, not an engine integration or playable build.

Reviewed upstream snapshot: `31319d32a8189b4870c819669834ed42b75c428a` (GPL-3.0). The upstream README states that the game is not included and a compatible user-owned PC 1.0 game folder is required.

Exact upstream source and submodule revisions are recorded in [`config/sa_modern.lock`](../config/sa_modern.lock). The four gitlink commits were read from the reviewed upstream Git tree; branch names are not used as pins.

## Dependency map

| Upstream component | Linux port use | Android decision | Initial milestone |
|---|---|---|---|
| Shared `src/Game` and `src/RenderWare` | Main game and RenderWare object libraries | Reuse only after the Android compile audit; preserve upstream per-source compiler flags and platform-unit exclusions | Compile a small, dependency-light source slice first |
| RWMBR / GLES2 renderer | Android-derived RenderWare renderer; Linux glue obtains a GL context through SDL2 | Reuse renderer sources selectively, but write Android glue that consumes the app's existing EGL/GL context; do not build SDL2's Linux window path | Verify renderer headers and GL entry-point loading independently |
| SDL2 | Linux window, input and gamepad layer | Do not use SDL2 as the Android window owner initially. The app already owns Activity lifecycle, GLSurfaceView and touch input. Add Android gamepad mapping separately | Adapt Android input and lifecycle contracts |
| OpenAL Soft >= 1.21 | Linux DirectSound subset and audio device | Build an Android ARM64 OpenAL Soft target or use a pinned Android-compatible build; preserve licence and notices | Audio is a later optional milestone |
| Ogg / Vorbis | Linux system `vorbisfile` and `ogg` for streamed audio | Provide pinned Android ARM64 builds or build from reviewed source; avoid host system libraries | Enable only after ABI and playback tests |
| FFmpeg | Optional movie playback and user-track decoders | Defer. It is a substantial Android ABI/licensing/package-size task; do not make it a blocker for the first game boot | Add after renderer and basic audio are stable |
| zlib 1.1.3, libpng 1.0.12, IJG libjpeg 6b | Built from upstream's patched `thirdparty/` copies | Reuse upstream's exact source and patch-generation process only after the source snapshot and licences are pinned | Build with the game-specific patches and flags |
| GLAD | GL function loader used by the Linux renderer | Review whether the existing Android GLES/EGL loader path can supply all required symbols; avoid duplicate or conflicting loaders | Decide during renderer compile spike |
| `gtasamf` | Embedded modding framework via required submodule | Runtime dependency if the selected upstream game path expects it; pin exact gitlink revision and audit Android assumptions | Do not equate it with general CLEO compatibility |
| `scm/compiler`, `scm/sources`, `datafiles/sources` | Pinned source/build-time submodules for scripts and data files | Keep as exact pinned revisions if the build pipeline needs them; they are not interchangeable with user game assets | Build-time pipeline only; no proprietary game files |
| Android NDK system libraries | Not applicable to Linux build | Use NDK-provided `android`, `log`, `EGL`, `GLESv2`, `dl`, `m` and pthread facilities as actually required by compiled sources | Link only libraries used by the Android target |

## Platform boundary

The Android app already has a JNI bridge and an engine-neutral host contract for:

- Activity resume/pause.
- Native window reference ownership and surface dimensions.
- GL context readiness.
- Touch telemetry and virtual input state.

The next engine work must consume this boundary rather than importing Linux's SDL2 window implementation. Android surface/context loss and recreation must be treated as normal lifecycle events; no renderer may retain a stale EGL context or native window.

## Build-system rules

1. Keep the Android target in its own CMake directory/target. Do not point Gradle at `port/linux/CMakeLists.txt` or simply set `GTASA_PORT_ARCH=aarch64`.
2. Preserve upstream's distinct language modes: the Linux target compiles most legacy game code as GNU C++98 with no exceptions/RTTI, while renderer and selected dependencies use newer standards. Android must match the source-specific requirements rather than applying C++17 globally.
3. Preserve upstream compile definitions, include ordering, patched third-party source generation and platform-unit exclusions. These affect compatibility and must be derived from the pinned source snapshot.
4. Pin all four declared submodules to the exact gitlink commits in `config/sa_modern.lock`. A source archive without those exact dependencies is incomplete.
5. Do not import Linux-only headers, pkg-config host paths, Linux shared libraries, SDL window glue, or host-built binaries into the Android ABI.
6. Keep Rockstar executables, game data, audio, textures and other proprietary assets out of the repository and APK. The user selects their own compatible PC 1.0 game folder.
7. Retain GPL-3.0 notices and provide the corresponding source and modifications when distributing a derivative.

## Recommended implementation sequence

### Gate A — source and submodule integrity
- Record the exact upstream commit and all four submodule gitlink revisions.
- Verify the required source trees are present before attempting an Android build.
- Produce a source inventory of platform-specific translation units and Linux-only includes.

### Gate B — compile-only Android slice
- Create an isolated Android engine CMake target.
- Compile a small, low-dependency set of shared engine/RenderWare units with the correct legacy flags.
- Keep the current launcher and diagnostic scene working while this target is introduced.
- Do not link or claim the full game until the slice compiles cleanly.

### Gate C — renderer bring-up
- Audit RWMBR against PC RenderWare 3.6 interfaces and the Android GLES2 context.
- Implement Android renderer glue and verify context recreation.
- Render a controlled test frame before loading game data.

### Gate D — game boot
- Add the required game/platform units, file paths, input and save-data paths.
- Load only user-selected game data after validation.
- Confirm a real game boot and menu before exposing gameplay settings.

### Gate E — optional systems
- Add OpenAL/Vorbis audio, then FFmpeg movies/user tracks, only with pinned Android ARM64 builds and licence review.
- Test physical controllers and touch-to-pad mapping.
- Add mod framework compatibility only after separate testing; do not advertise CLEO or arbitrary mod support based on the framework name alone.

## Acceptance criteria for the next code change

The next code change should verify the lock file's structure and report missing/mismatched submodule checkouts clearly. It must not download or execute unreviewed code. CI must continue to build the existing ARM64 launcher while that audit is added.
