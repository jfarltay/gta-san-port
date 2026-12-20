# Android source groups and platform-dependency audit

**Upstream:** `Almamu/sa_modern`  
**Pinned revision:** `31319d32a8189b4870c819669834ed42b75c428a`  
**Audit input:** upstream `port/linux/CMakeLists.txt` and `port/linux/platform-units.cmake` at the pinned revision.

This is a source-selection audit, not a claim that the game core has already been ported or linked.

## 1. Source groups to reuse

| Group | Upstream location | Android treatment |
|---|---|---|
| Game logic | `src/Game/**` | Reuse portable units after excluding platform replacements listed below. |
| RenderWare core | `src/RenderWare/**` | Reuse portable units; exclude D3D9 driver units and use the GLES2/RWMBR implementation. |
| GLES2 renderer | `port/linux/renderer/RWMBR/**`, `port/linux/renderer/glue/**`, `port/linux/renderer/pipes/**` | Candidate renderer source. Requires Android EGL/GLES integration and removal/replacement of Linux-only glue. |
| Shared render queue | `port/linux/renderer/RWMBR/SDK/rq/**` | Reuse the GLES2 backend path; verify generated backend table and build flags. |
| Third-party libraries | `thirdparty/**` | Reuse upstream's bundled, licensed sources and exact build configuration where compatible. |
| Script compiler and scripts | `scm/compiler`, `scm/sources` | Build or consume generated game script assets; submodules must be checked out at their recorded gitlink revisions. |
| Data files | `datafiles/sources` | Build/consume generated data assets; verify exact submodule revision and licensing. |

## 2. Units that must not enter the Android target unchanged

Upstream's Linux port explicitly replaces or excludes these platform-specific units. Android needs its own implementation or a deliberate no-op where the feature is not used.

### Desktop/window and operating-system layer
- `src/Game/win/osw.cpp`
- `src/Game/win/crashreport.cpp`
- `src/Game/IOP/cdstream/eecdstream_osw.cpp`

### Networking
- `src/Game/Network/NetworkPC.cpp` (upstream notes this is not used by the single-player game).

### Audio
- PC audio device units: `AEAudioHardwarePC.cpp`, `AEAudioChannel.cpp`, `AEStaticChannel_PC.cpp`, `AEStreamingChannel.cpp`, `AESmoothFadeThread.cpp`.
- `src/Game/Audio/AEUserRadioTrackManager.cpp` needs an Android-compatible decoder/player path or a deliberate feature fallback.
- Upstream Linux substitutes OpenAL/FFmpeg or null implementations; those are not automatically Android-ready.

### D3D9 game pipelines and RenderWare driver
- `src/Game/Pipes/MBR/CustomBuildingDNPipeline.cpp`
- `src/Game/Pipes/MBR/CustomBuildingPipeline.cpp`
- `src/Game/Pipes/MBR/CustomCarEnvMapPipeline.cpp`
- `src/Game/Pipes/MBR/CustomPipelinesCommon.cpp`
- `src/Game/RwStuff/d3d9raster.c`, `d3d9texdic.c`, `TexturePool.cpp`
- All D3D9 driver/plugin units enumerated in upstream `port/linux/platform-units.cmake`, including `src/RenderWare/driver/d3d9/**`, D3D9 plugin implementations, and the listed MBR native driver unit.

### CPU-specific units
- `src/RenderWare/driver/common/cpuext.c`
- `src/RenderWare/driver/common/ssematml.c`

These need the upstream portable/GCC-compatible forms or an ARM64-safe implementation. Do not assume x86 assembly is valid for Android ARM64.

## 3. Android services required before a real game target can link

| Service | Existing project boundary | Required integration |
|---|---|---|
| Lifecycle and app thread | Android host / render worker | Drive the upstream game lifecycle on a controlled thread. |
| Graphics context | Android EGL adapter | Supply a current EGL context and initialize RWMBR/GLES2 against Android's GLESv2. |
| Input | Native input bridge | Translate touch/gamepad events into the game's control system. |
| Paths and storage | Game-data importer/mount | Resolve the user's compatible game data, writable saves/settings, and asset paths. |
| File I/O / streaming | Game-data mount | Replace desktop path and asynchronous I/O assumptions where needed. |
| Audio | Not yet an upstream Android audio backend | Implement Android audio output and connect game mixer/device callbacks. |
| Timing / synchronization | Android clock and native worker | Map upstream timing, thread, mutex, and semaphore expectations to Android/NDK. |
| Dialogs / settings | Android UI | Replace desktop dialogs and configuration surfaces. |

## 4. Build rules for the next code change

1. Keep the existing launcher target building with its current default configuration.
2. Do not compile the whole `port/linux` target on Android: it is a desktop application using Linux/SDL platform code.
3. Build a reviewed source manifest in a separate opt-in Android target. Never use a broad `src/Game/**` glob until every platform unit is excluded.
4. Keep the manifest compile-only until the platform services and game entry point are connected.
5. Keep proprietary GTA game data out of the repository and CI artifacts.

## 5. Honest status

- The Android app's current native runtime remains a diagnostic scaffold.
- The existing optional GLES2 slice is not the full renderer/game and is not a playable game build.
- This audit identifies the upstream source boundaries and Android replacement work. It does not claim that any upstream gameplay source has been compiled for Android yet.
