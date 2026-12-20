# First Android GLES2 renderer compile slice

## Pinned source

This gate targets only:

`port/linux/renderer/RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp`

from `Almamu/sa_modern` revision
`31319d32a8189b4870c819669834ed42b75c428a`, as recorded in
`config/sa_modern.lock`. The file is upstream GPL-3.0 source and must remain
subject to the upstream license and notice requirements.

## Why this is the first slice

The upstream GLES2 renderer CMake block includes the shader builder as a
shared renderer source, while the other GLES2 backend files and
`renderer/glue/rwmbr_gl.cpp` bring in context, GL loader, render-queue,
window and platform dependencies. The shader builder is a narrower first
translation unit: it builds GLSL source strings and uses the renderer's
shader flags and RenderQueue declarations. It is not a complete renderer
backend and does not draw a game frame by itself.

The source includes `RQES2.h`, `RQShader.h` and `OSSystem.h`. Its include
path therefore needs the upstream source tree, RenderWare public headers,
vendored GLAD headers, renderer SDK and OS wrapper directories. The Android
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
