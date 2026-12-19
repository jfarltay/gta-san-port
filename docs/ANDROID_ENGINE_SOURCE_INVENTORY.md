# Android engine source inventory

## Scope and pinned upstream

This inventory is based on `Almamu/sa_modern` at
`31319d32a8189b4870c819669834ed42b75c428a`, the revision recorded in
`config/sa_modern.lock`.

The inspected upstream tree contains `port/linux/CMakeLists.txt` and
`port/linux/platform-units.cmake`, but no `port/android/` directory.
Therefore, the Linux port is a useful source and compatibility reference,
not an Android build target that can simply be enabled by selecting ARM64.

## Source groups

| Group | Upstream location | Android treatment |
|---|---|---|
| Shared game logic | `src/Game/` | Keep shared units where possible; compile failures and OS assumptions must be audited individually. |
| RenderWare core | `src/RenderWare/` | Reuse shared core and GLES2-capable renderer code after verifying Android headers, ABI and driver assumptions. |
| GLES2 renderer implementation | `port/linux/renderer/` | Candidate source for the Android renderer; do not assume every Linux renderer unit is Android-ready. |
| Linux window and event loop | `port/linux/platform/window_sdl2.cpp`, `osw_linux.cpp` and related platform files | Do not use as Android window owner. Android Activity/Surface lifecycle must own the native window and feed the engine host contract. |
| Linux input | `port/linux/platform/pads_sdl2.cpp`, `dinput_port.cpp` | Replace SDL event ownership with Android touch/gamepad input bridge; preserve engine-facing input semantics. |
| Linux paths/settings | `port/linux/platform/paths.cpp`, `settings.cpp`, `win32.cpp` | Implement Android app-private storage and user-selected game-data paths; avoid Linux home/XDG assumptions. |
| Audio device | `port/linux/audio/dsound_openal.cpp` | Candidate adaptation using Android-compatible OpenAL Soft or another supported audio backend; validate device lifecycle and threading. |
| Movies/user tracks | `port/linux/movie/`, `port/linux/audio/usertracks_ffmpeg.cpp` | Defer from the first compile slice; optional dependencies and codecs should not block core bring-up. |
| Linux-only platform replacements | Listed in `port/linux/platform-units.cmake` | Treat as a map of units that Linux replaces, not as an Android exclusion list. Each replacement needs an Android-specific decision. |

## Important build findings

1. `port/linux/CMakeLists.txt` builds the shared game and RenderWare sources,
   then adds Linux platform code, renderer code, audio and optional media
   integrations. Its target is not a ready-made Android target.
2. The Linux renderer includes GLES2-oriented code under
   `port/linux/renderer/RWMBR/SDK/gl2toes2/` and the RenderWare MBR driver.
   This is the most relevant rendering source family to inspect for an
   Android compile-only slice.
3. The Linux platform layer includes SDL2 window and controller handling.
   Android must not create a second competing owner for the Activity surface.
4. The Linux audio implementation uses OpenAL and POSIX/Win32 compatibility
   code. It needs an Android NDK dependency and lifecycle review before use.
5. The source lock pins submodules. Android integration must preserve those
   exact revisions and the upstream GPL-3.0 obligations.

## First integration boundary

The next implementation should be a small Android-only CMake target that
compiles a carefully selected, dependency-light source slice and links it to
the existing JNI host contract. It should not yet compile the complete game,
SDL2 window layer, FFmpeg movie/user-track code, or proprietary game assets.

Before adding each upstream translation unit, record:
- its exact upstream path and pinned revision;
- its required include directories and compile definitions;
- any Linux/Windows API assumptions;
- whether it is shared, needs a thin Android adapter, or must be replaced;
- a real NDK compile result.

## Explicitly not claimed

This inventory does not mean the GTA engine is integrated or playable.
The current app remains a launcher/diagnostic host until the engine sources
are integrated, linked, and tested with compatible user-supplied game data.


## Renderer source-slice inspection (pinned revision)

A second pass inspected the renderer directory layout at the same pinned
revision. There is no standalone `port/linux/renderer/CMakeLists.txt`;
the Linux port's root CMake file owns renderer source selection and target
wiring. The renderer tree is split across:

- `renderer/glue/`: integration glue, including
  `rwmbr_gl.cpp`, `rwmbr_os.cpp`, `rwmbr_pipes.cpp` and custom-pipeline
  registration. These files must be treated as a coupled integration layer,
  not individually added by filename alone.
- `renderer/RWMBR/SDK/`: the RWMBR driver and SDK support, including
  `gl2toes2/`, `rq/`, `os/`, `plugin/`, `world/` and SDK source/include
  trees. The presence of GLES2-oriented code does not prove that the whole
  SDK is Android-compatible.
- `renderer/pipes/`: game-specific pipeline implementations. They depend on
  the renderer glue and RenderWare interfaces and are not a standalone
  first compile target.
- `renderer/OSWrapper/` and `renderer/Code/`: platform/renderer support
  layers that need include and API auditing before inclusion.

The top-level Linux CMake file also applies a Linux compatibility header,
Linux platform compile definitions, C++98/no-exceptions/no-RTTI settings,
source-specific precompiled-header rules, and third-party dependency wiring.
Those settings cannot be copied wholesale into the Android NDK target.

## Revised first renderer gate

Do not add a guessed subset of renderer translation units to the Android
library yet. The next valid gate is to reproduce the upstream renderer's
exact source list and compile definitions from its root CMake logic, then
classify every selected unit as:
1. shared and NDK-compatible;
2. requiring a narrow Android adapter; or
3. Linux-specific and excluded/replaced.

The first real renderer compile should be a separate object-library target
behind an explicit opt-in CMake option, so it cannot silently change the
working JNI bootstrap. It must be enabled only after the pinned upstream
checkout and its submodules are available in CI. A successful bootstrap APK
alone must never be reported as an engine-source compile.


## Exact upstream GL ES 2 renderer selection

The pinned upstream `port/linux/CMakeLists.txt` was inspected through its
renderer target definition. With the GL ES 2 backend selected, its renderer
source families are:

- `renderer/RWMBR/SDK/driver/mbr/*.cpp`
- `renderer/RWMBR/SDK/rq/*.cpp`, excluding the dispatch/backend table units
  from the generic renderer target; the GL ES 2 backend sources are selected
  separately from `rq/es2/*.cpp`.
- `renderer/RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp`
- `renderer/RWMBR/SDK/gl2toes2/*.cpp`
- `renderer/RWMBR/SDK/world/pipe/p2/mbr/*.cpp`
- `renderer/RWMBR/SDK/src/pipe/p2/mbr/*.cpp`
- `renderer/RWMBR/SDK/plugin/skin2/mbr/*.cpp`
- `renderer/RWMBR/SDK/plugin/matfx/mbr/*.cpp`
- `renderer/glue/*.cpp`, with `glue/rwmbr_gl.cpp` included in the GLES2
  render-queue backend source set.

The upstream target also compiles the game-specific custom pipeline files
from `renderer/pipes/` with game flags, and links the RenderWare core,
vendored GLAD loader and SDL2. The GL ES 2 backend is the relevant first
Android graphics path; Vulkan is not part of the first Android bring-up.

## Android-specific adaptation boundary

The upstream renderer's requirement for SDL2 is not a requirement to use SDL2
as Android's window owner. The Android host already receives the
`ANativeWindow` and GL lifecycle notifications through the JNI contract.
The Android renderer adapter must therefore provide a current EGL/GLES
context and renderer-facing context/window hooks without allowing SDL2 to
create or own a competing window. The source families above still need a
compile audit for SDL includes, GL loader assumptions, POSIX calls, and
platform-specific headers before any are enabled in the Android target.

The renderer source list is now known, but it has **not** been compiled with
the Android NDK in this repository. Do not treat source-list discovery as a
successful renderer build.
