# Phase 3 — Android GLES renderer foundation (steps 11–15)

This phase establishes and reports the graphics capabilities of the Android EGL context. It is a prerequisite for adapting the pinned upstream RenderWare GLES backend; it does not link or initialize that backend yet.

## Step 11 — Prefer an ES 3 context
The EGL host first requests an ES 3-capable window config and ES 3 context. If the device cannot provide one, it falls back to an ES 2 config/context so the diagnostic host can still open. The active client version is exposed for diagnostics.

## Step 12 — Query the real device capabilities
A dedicated Android GLES probe runs only after the render thread has made its EGL context current. It records the GL ES version, maximum texture/renderbuffer dimensions, and maximum multisample count.

## Step 13 — Detect renderer features safely
The probe reports framebuffer blit and multisample support from the ES version and detects ETC2, DXT1, S3TC, ASTC LDR, and anisotropic filtering. ES 3 extension enumeration uses glGetStringi; ES 2 uses the extension string. It does not assume a compression format merely because the device is ARM64.

## Step 14 — Connect capability reporting to the render host
The render worker logs one capability line when a new EGL context is created. Surface recreation re-runs the probe, so the log reflects the context actually in use rather than stale values.

## Step 15 — Keep unsupported devices and upstream boundaries explicit
ES 2 remains a host-only fallback. The pinned upstream GLES renderer needs ES 3 operations such as framebuffer blitting; an ES 2 context is therefore not considered ready for upstream RenderWare. The existing upstream object-library compile gate remains compile-only: the Linux glue still contains non-Android window/context and OS/thread services, and the Game/RenderWare objects are not linked into the app.

## Validation status
- Source-level integration: Android EGL context negotiation and capability logging are wired into the native render worker.
- Build/CI: see the GitHub Actions run attached to the latest branch commit; do not treat a queued or running workflow as a pass.
- Device validation still required: confirm ES 3 selection and capability output on a physical Android device.
- Gameplay is not claimed: the diagnostic scene remains in place; no GTA simulation or RenderWare frame is running.
