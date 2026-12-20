# First Android GLES2 renderer compile slice

## Pinned source

This gate targets the pinned GLES2 render-queue translation units:

- `RQES2ATCConversion.cpp`
- `RQES2Buffer.cpp`
- `RQES2Debug.cpp`
- `RQES2Misc.cpp`
- `RQES2Shader.cpp`
- `RQES2ShaderBuilder.cpp`
- `RQES2State.cpp`
- `RQES2Texture.cpp`

All eight files are under `port/linux/renderer/RWMBR/SDK/rq/es2/`

from `Almamu/sa_modern` revision
`31319d32a8189b4870c819669834ed42b75c428a`, as recorded in
`config/sa_modern.lock`. The file is upstream GPL-3.0 source and must remain
subject to the upstream license and notice requirements.

## Why this is the first slice

These eight files form the GLES2 render-queue backend slice. They cover shader construction, shader state, buffers, textures and small conversion/debug helpers. They remain an object-library compile target only: the slice is not yet linked into the app, and it does not draw a game frame by itself.

The sources include renderer SDK, RenderWare, GL and OS-wrapper headers. Their include paths use the upstream source tree, RenderWare public headers, vendored GLAD headers, renderer SDK and OS wrapper directories. The Android
host's GLES2 link remains separate from this compile-only object target.

## CMake gate

The Android CMake project now has two opt-in settings:

- `GTASAN_ENABLE_UPSTREAM_RENDERER_SLICE` (default `OFF`);
- `GTASAN_SA_MODERN_ROOT` (path to the pinned upstream checkout).

When enabled, CMake checks that the exact source file exists and creates
`gtasan_upstream_es2_shader_builder` as an object-library target. It does
not add the object to `gtasan_native`, so the existing JNI/EGL diagnostic
host remains unchanged. A missing source path produces a clear configure
error instead of silently skipping the requested compile.

## Current verification boundary

The normal Android CI build still uses the default option (`OFF`), because
the workflow does not currently check out the pinned upstream source and its
submodules. A successful normal APK build therefore verifies that the new
opt-in gate does not disturb the bootstrap; it does **not** verify compilation
of the upstream shader builder.

The next gate is to provide the pinned upstream checkout to CI, enable this
option in a separate compile job, and fix issues reported by the actual NDK
compiler. Only after this object compiles should the next renderer source
family be considered.

## Not claimed

This object target is compile-only. It does not link the full RenderWare
renderer, initialize the GTA game, load user game data, or make the app
playable.
