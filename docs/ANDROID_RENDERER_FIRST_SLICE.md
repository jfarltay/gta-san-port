# First Android GLES2 renderer compile slice

## Pinned source

This gate targets the pinned GLES2 render-queue backend, renderer glue, and shared queue translation units:

- `RQES2ATCConversion.cpp`
- `RQES2Buffer.cpp`
- `RQES2Debug.cpp`
- `RQES2Misc.cpp`
- `RQES2Shader.cpp`
- `RQES2ShaderBuilder.cpp`
- `RQES2State.cpp`
- `RQES2Texture.cpp`

The same object target now includes nineteen selected GL2 compatibility units from `port/linux/renderer/RWMBR/SDK/gl2toes2/`: `EmuMisc.cpp`, `EmuTextureUsage.cpp`, `EmuMatrices.cpp`, `EmuRenderState.cpp`, `EmuBufferReading.cpp`, `EmuImmRendering.cpp`, `EmuLighting.cpp`, `ImplState.cpp`, `EmuCustomShader.cpp`, `EmuDebug.cpp`, `ImplInternal.cpp`, `ImplSkinning.cpp`, `ImplArrays.cpp`, `ImplEnvMap.cpp`, and `ImplPCPipes.cpp`, plus `EmuRenderTarget.cpp`, `ImplDebugging.cpp`, `ImplShader.cpp`, and `ImplShaderCache.cpp`. They cover fixed-function emulation, custom shader state, debug toggles, internal shutdown hooks, skinning, stored vertex/index arrays, environment mapping, and PC-specific shader pipeline state; they are compile-only and are not linked into the Android app.

The object target now additionally compiles the pinned MBR GLES2 driver family: `DXTTextureSwizzler.cpp`, `baconvgl.cpp`, `baim2dgl.cpp`, `baintogl.cpp`, `bantexgl.cpp`, `barstate.cpp`, `basprigl.cpp`, `bastdogl.cpp`, `bautilgl.cpp`, `bawines2.cpp`, `d3d8tex.cpp`, `drvequat.cpp`, `texcreate.cpp`, and `xboxtex.cpp`. It also compiles the world/Im3D GLES2 pipeline units `nodeOpenGLAtomicAllInOne.cpp`, `nodeOpenGLWorldSectorAllInOne.cpp`, `opengllights.cpp`, `openglpipe.cpp`, and `nodeOpenGLSubmitNoLight.cpp`, plus the skin2/matfx units `skinmbr.cpp`, `x86matbl.cpp`, and `effectPipesMBR.cpp`. It also compiles the three PC custom-pipeline adapters `port/linux/renderer/pipes/CustomBuildingDNPipeline.cpp`, `CustomBuildingPipeline.cpp`, and `CustomCarEnvMapPipeline.cpp`. These files are still compile-only and are not linked into the Android app.

The same object target also compiles all four pinned renderer glue files: `port/linux/renderer/glue/rwmbr_gl.cpp`, `rwmbr_os.cpp`, `rwmbr_pipes.cpp`, and `rwmbr_custompipes.cpp`. The two pipeline glue files map the PC D3D9 RenderWare pipeline entry points to the GLES2 world, Im3D, skinning and custom-pipeline implementations. They remain compile-only. It also compiles shared render-queue files `RQBuffer.cpp`, `RQDraw.cpp`, `RQMath.cpp`, `RQTexture.cpp`, and `RenderQueue.cpp` under `port/linux/renderer/RWMBR/SDK/rq/`.

All eight files are under `port/linux/renderer/RWMBR/SDK/rq/es2/`

from `Almamu/sa_modern` revision
`31319d32a8189b4870c819669834ed42b75c428a`, as recorded in
`config/sa_modern.lock`. The file is upstream GPL-3.0 source and must remain
subject to the upstream license and notice requirements.

## Why this is the first slice

Together, the GLES2 files, renderer glue, and shared queue files form a broader compile-only slice. They cover shader construction/state, buffers, textures, queue commands, and the OS/render-queue boundary. They remain an object-library target only: they are not linked into the app and do not draw a game frame by themselves.

The sources include renderer SDK, RenderWare, GL and OS-wrapper headers. The eight GL2 compatibility units use the upstream C++11 translation-unit mode (`-std=gnu++11`) and the upstream warning suppression for this renderer layer. Their include paths use the upstream source tree, RenderWare public headers, vendored GLAD headers, renderer SDK and OS wrapper directories. The Android
host's GLES2 link remains separate from this compile-only object target.

## CMake gate

The Android CMake project now has two opt-in settings:

- `GTASAN_ENABLE_UPSTREAM_RENDERER_SLICE` (default `OFF`);
- `GTASAN_SA_MODERN_ROOT` (path to the pinned upstream checkout).

When enabled, CMake checks that every requested source file exists and creates
`gtasan_upstream_es2_renderer` as an object-library target. It does
not add the object to `gtasan_native`, so the existing JNI/EGL diagnostic
host remains unchanged. A missing source path produces a clear configure
error instead of silently skipping the requested compile.

## Current verification boundary

The Android CI workflow checks out the pinned upstream tree and enables this compile gate in the debug APK build. The compile-only coverage currently includes eight GLES2 backend files, four renderer glue files, five shared render-queue files, and nineteen GL2 compatibility files, fourteen MBR driver files, five world/Im3D pipeline files, and three skin2/matfx plugin files. The next gate is to resolve any compiler issues surfaced by the expanded driver and pipeline coverage, then audit platform glue and game-side dependencies before attempting runtime linking.

## Not claimed

This object target is compile-only. It does not link the full RenderWare
renderer, initialize the GTA game, load user game data, or make the app
playable.


## Remaining renderer glue compile gate

The NDK compile-only slice now includes `rwmbr_pipes.cpp` and `rwmbr_custompipes.cpp` in addition to the existing GL/EGL-facing glue. This checks the upstream RenderWare pipeline-name forwarding and custom pipeline adapter translation units against the pinned Android GLES2 renderer headers. The objects are not linked into the app; the Android host contract and runtime renderer initialization are still separate work.


## Custom game-pipeline compile gate

The compile-only target now includes the three PC custom GLES2 pipeline adapters used for day/night buildings, building materials, and vehicle environment maps. Their source and game-header include roots are explicit in the Android CMake target. This checks source compatibility only; no custom pipeline is registered or executed by the app yet.


## Render-queue dispatch compile gate

The Android build now compiles the upstream backend dispatch and the GLES2 backend table as separate object targets. The generated backend list names only `gles2`, matching the intended Android renderer choice, while the table target uses the pinned upstream prefix header. This validates the compile-time boundary between shared RenderQueue code and the selected GLES2 backend; it does not link or start that backend.
