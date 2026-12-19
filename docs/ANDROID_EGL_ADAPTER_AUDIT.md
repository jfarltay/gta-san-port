# Android GLES2 window/context adapter audit

## Audited source and revision

This audit uses `Almamu/sa_modern` at the exact pinned revision
`31319d32a8189b4870c819669834ed42b75c428a`.

Files inspected:
- `port/linux/renderer/glue/rwmbr_gl.cpp`
- `port/linux/renderer/glue/rwmbr_os.cpp`
- `port/linux/platform/platform.h`
- `port/linux/platform/window_sdl2.cpp`

This is a source-interface audit, not a compiled renderer integration.

## Renderer-facing window contract

The GLES2 glue does not call SDL directly. It calls the following
platform-facing functions declared in `platform.h`:

| Function | Use in renderer | Android implementation requirement |
|---|---|---|
| `PortWindowCreateGLContext()` | Called by `PortRendererCreateContext()` before render-queue initialization | Create or validate an EGL ES context for the Activity-owned native window; make the context current before loading GL entry points. |
| `PortWindowGLMakeCurrent(bool)` | Moves the context between the startup thread and the render-queue thread | Implement explicit EGL context bind/unbind on the calling thread. Do not assume the context remains current on the Activity thread. |
| `PortWindowGetDrawableSize(int*, int*)` | Used by the swap path to size the default framebuffer viewport | Return current pixel dimensions of the Android EGL surface. |
| `PortWindowGLGetProcAddress(const char*)` | Platform GL procedure lookup contract | Resolve through `eglGetProcAddress` with an NDK-compatible fallback for exported GLES symbols. |
| `PortWindowSwap(bool)` | Called after the renderer draws its back buffer | Present through `eglSwapBuffers`; apply the requested swap interval only when supported and on the correct EGL display/surface. |
| `PortWindowRefreshRate()` | Display pacing information | Return a verified Android display refresh rate or 0 when unavailable. |
| `PortWindowLastError()` | Reports context-creation failure | Preserve an actionable EGL error string/code for startup diagnostics. |

The Android implementation must also respect the existing
`ANativeWindow` lifetime. A Java Surface replacement or Activity pause can
invalidate the EGLSurface; the EGL adapter must destroy/recreate the EGLSurface
at the appropriate lifecycle boundary and must not retain a stale native
window.

## GL loader and feature gates

`rwmbr_gl.cpp` includes the upstream `platform/gl_loader.h` and uses GLAD
function pointers and capability flags. It calls the GLES2 baseline and
conditionally uses later functionality, including:
- framebuffer blitting;
- multisample renderbuffer storage;
- internal-format sample-count queries;
- optional RGBA16 normalized texture/renderbuffer support.

The source checks capability flags such as
`GLAD_GL_ES_VERSION_3_0`, `GLAD_GL_ES_VERSION_3_1`, and
`GLAD_GL_EXT_texture_norm16` before enabling the optional paths. The Android
adapter must initialize the exact upstream GL loader only after an EGL context
is current. It must not advertise a capability solely because a symbol lookup
returned a non-null address; the active context version/extensions must also
be checked.

The first Android renderer target should use the GLES2 backend and allow
unsupported optional features to remain disabled. Do not force ES 3.x or
RGBA16 support on devices that do not report them.

## Thread and lifecycle constraints

The renderer glue's `PortRendererOpen()` creates the GL context, makes it
current, initializes the render queue, then the render queue takes ownership
of current-context work through `OS_ThreadMakeCurrent()` /
`OS_ThreadUnmakeCurrent()`. The renderer's swap is performed on that render
thread. Therefore:
1. EGL context ownership must be transferred deliberately between threads;
2. no thread may use the context while another thread owns it;
3. pause, surface destruction and context loss must stop or synchronize render
   work before destroying EGL resources;
4. resume must recreate or rebind the EGL surface/context and reload GL state
   if the context was lost.

The existing JNI host currently records lifecycle and native-window state but
does not create EGL resources, load GLAD, or perform a renderer-thread handoff.
It is not yet an EGL adapter.

## Boundary decision

Implement the Android window contract as a separate adapter that owns EGL
display/config/context/surface state and consumes the Android host's
`ANativeWindow` lifecycle. Keep the JNI bridge as a translator only. Do not
let SDL2 create a second window or EGL context for the same Activity surface.

Before compiling upstream renderer units, verify the precise loader header
and source dependencies and add the adapter behind a dedicated CMake option.
The normal bootstrap target must continue to build with that option disabled.

## Not yet completed

- No EGL adapter has been implemented in this commit.
- No upstream renderer translation unit has been compiled with the Android
  NDK in this commit.
- No game rendering or gameplay is claimed.
