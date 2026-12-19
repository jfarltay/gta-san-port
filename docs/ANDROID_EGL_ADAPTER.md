# Android EGL adapter implementation

The native project now contains an initial Android EGL ES2 adapter:

- `android_egl.h/.cpp` owns EGL display, config, ES2 context, window surface,
  and an acquired `ANativeWindow` reference.
- It exposes context make-current/unbind, buffer swap with a requested interval,
  drawable-size query, EGL procedure lookup, readiness and error reporting.
- CMake compiles the adapter and links the Android EGL and GLESv2 libraries.

## Important integration boundary

This is an independently buildable adapter layer, not yet wired into
`android_host` or the upstream RenderWare platform contract. The JNI bridge
remains unchanged. No upstream renderer sources are compiled by this change.

The adapter records the thread that creates the context. `make_current`,
`swap`, replacement via `create`, and `destroy` are restricted to that owner
thread; calls from another thread fail instead of attempting unsafe EGL
teardown. The renderer must call `make_current(false)` on the owner thread
before relinquishing the context. Surface/context destruction must still be
coordinated with the render thread; do not destroy EGL resources while
renderer work may still be using them. The current adapter does not itself
implement the full pause/resume and surface-replacement handshake.

The refresh-rate function currently returns 0 because the Android Java host
does not yet pass a verified display refresh rate. GL procedure lookup is
provided by `eglGetProcAddress`; GLAD initialization and capability checks
remain to be integrated after a current context is established.

## Verification

The Android CI build is the first compile check for the new NDK-facing source
and EGL/GLES2 link dependencies. A successful bootstrap build does not prove
that the upstream renderer is linked or that the game is playable.
