#include "android_egl.h"
#include "android_platform_services.h"
#include "android_host.h"
#include "android_render_diagnostics.h"

#include "gl_loader.h"

#include <rwcore.h>
#include <rpworld.h>

#include <string>
#include <android/log.h>

namespace {
std::string user_path;
}

bool PortWindowCreateGLContext() {
    ANativeWindow* window = gtasan::android_host::acquire_surface();
    if (!window) return false;
    const bool context_ready = gtasan::android_egl::create(window);
    ANativeWindow_release(window);
    if (!context_ready) return false;

    // sa_modern's desktop window layer loads GLAD immediately after making
    // its context current. Android must do the same before PortRendererMakeCurrent
    // binds the back buffer or RenderQueue executes rqInit. Without this step,
    // the generated GL entry points remain null and the first renderer calls
    // can leave the app on a black surface despite a valid EGL context.
    if (!PortLoadGL(gtasan::android_egl::get_proc_address, false)) {
        __android_log_print(ANDROID_LOG_ERROR, "GTASAN_EGL",
                            "OpenGL ES function loading failed after EGL creation");
        gtasan::android_egl::destroy();
        return false;
    }

    // A successful loader call is not enough: this renderer's resolve path
    // requires the ES 3.0 BlitFramebuffer entry point. Fail before RenderWare
    // starts issuing commands rather than allowing a silent black frame.
    const GLubyte* version = glGetString(GL_VERSION);
    if (!version || !GLAD_GL_ES_VERSION_3_0 || !gtasa_gl.BlitFramebuffer) {
        __android_log_print(ANDROID_LOG_ERROR, "GTASAN_EGL",
                            "Renderer requires GLES 3.0 and glBlitFramebuffer; version=%s, ES3=%d, blit=%s",
                            version ? reinterpret_cast<const char*>(version) : "unavailable",
                            GLAD_GL_ES_VERSION_3_0 ? 1 : 0,
                            gtasa_gl.BlitFramebuffer ? "available" : "missing");
        gtasan::android_egl::destroy();
        return false;
    }
    int drawable_width = 0;
    int drawable_height = 0;
    gtasan::android_egl::drawable_size(&drawable_width, &drawable_height);
    if (drawable_width <= 0 || drawable_height <= 0) {
        __android_log_print(ANDROID_LOG_ERROR, "GTASAN_EGL",
                            "GLES context is ready but EGL drawable has invalid size %dx%d",
                            drawable_width, drawable_height);
        gtasan::android_egl::destroy();
        return false;
    }
    glViewport(0, 0, drawable_width, drawable_height);
    const GLenum viewport_error = glGetError();
    if (viewport_error != GL_NO_ERROR) {
        __android_log_print(ANDROID_LOG_ERROR, "GTASAN_EGL",
                            "Initial GLES viewport failed: 0x%04x",
                            static_cast<unsigned>(viewport_error));
        gtasan::android_egl::destroy();
        return false;
    }
    __android_log_print(ANDROID_LOG_INFO, "GTASAN_EGL",
                        "GLES renderer ready: %s; drawable=%dx%d",
                        reinterpret_cast<const char*>(version), drawable_width, drawable_height);
    return true;
}
void PortWindowSetTitle(const char*) {}
void PortWindowGLMakeCurrent(bool current) {
    using namespace gtasan::android_render_diagnostics;
    context_handoff_calls.fetch_add(1, std::memory_order_relaxed);
    if (!gtasan::android_egl::make_current(current)) {
        context_handoff_failures.fetch_add(1, std::memory_order_relaxed);
        __android_log_print(ANDROID_LOG_ERROR, "GTASAN_EGL",
                            "RenderWare context handoff failed (current=%d): %s",
                            current ? 1 : 0, gtasan::android_egl::last_error());
        return;
    }
    context_handoff_success.fetch_add(1, std::memory_order_relaxed);
    if (current) {
        const GLubyte* version = glGetString(GL_VERSION);
        const GLenum error = glGetError();
        if (!version || error != GL_NO_ERROR) {
            context_handoff_failures.fetch_add(1, std::memory_order_relaxed);
            __android_log_print(ANDROID_LOG_ERROR, "GTASAN_EGL",
                                "RenderWare thread has no usable GLES context: version=%s glError=0x%04x",
                                version ? reinterpret_cast<const char*>(version) : "null",
                                static_cast<unsigned>(error));
        }
    }
}
void PortWindowGetDrawableSize(int* width, int* height) { gtasan::android_egl::drawable_size(width, height); }
void* PortWindowGLGetProcAddress(const char* name) { return gtasan::android_egl::get_proc_address(name); }
void PortWindowSwap(bool vsync) {
    gtasan::android_render_diagnostics::swap_calls.fetch_add(1, std::memory_order_relaxed);
    if (!gtasan::android_egl::swap(vsync)) {
        gtasan::android_render_diagnostics::swap_failures.fetch_add(1, std::memory_order_relaxed);
        __android_log_print(ANDROID_LOG_ERROR, "GTASAN_EGL",
                            "RenderWare frame presentation failed: %s",
                            gtasan::android_egl::last_error());
        return;
    }
    gtasan::android_render_diagnostics::swap_success.fetch_add(1, std::memory_order_relaxed);
}
const char* PortWindowLastError() { return gtasan::android_egl::last_error(); }
void PortWindowKeepAlive(const char*) {}
bool PortTakeScreenshotRequest(char*, unsigned) { return false; }
bool portRateTrace = false;
unsigned long long portRateQueueWait = 0;
unsigned portRateQueueFlushes = 0;
unsigned portRateQueueFinishes = 0;
void PortWaitNote(const char*, const void*) {}

char* InitUserDirectories() {
    const std::string root = gtasan::android_platform::files_directory();
    if (root.empty()) return nullptr;
    user_path = root + "/GTA San Andreas User Files";
    if (!gtasan::android_platform::ensure_directory(user_path)) return nullptr;
    return user_path.data();
}

// Touch input is mapped by the Android host; the desktop mouse warp has no Android target.
void PortWindowWarpMouse(int, int) {}

// Android currently routes touch and virtual-pad input through the host bridge;
// no desktop keyboard state is exposed to the upstream startup-window logic.
bool PortWindowIsShiftDown(bool right) {
    (void)right;
    return false;
}
