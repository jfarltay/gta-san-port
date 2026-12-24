#include "android_egl.h"

#include <EGL/eglext.h>
#ifndef EGL_OPENGL_ES3_BIT_KHR
#define EGL_OPENGL_ES3_BIT_KHR 0x0040
#endif
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <mutex>
#include <thread>

namespace gtasan::android_egl {
namespace {
std::mutex state_mutex;
EGLDisplay display = EGL_NO_DISPLAY;
EGLConfig config = nullptr;
EGLContext context = EGL_NO_CONTEXT;
EGLSurface surface = EGL_NO_SURFACE;
ANativeWindow* native_window = nullptr;
int surface_width = 0;
int surface_height = 0;
int refresh_hz = 0;
char error_text[192] = "EGL not initialized";
std::thread::id context_thread;
bool context_thread_set = false;

void set_error(const char* operation) {
    const EGLint code = eglGetError();
    std::snprintf(error_text, sizeof(error_text), "%s failed (EGL error 0x%04x)",
                  operation, static_cast<unsigned>(code));
}

void reset_locked() {
    if (display != EGL_NO_DISPLAY) {
        // Only unbind this EGL context when it is actually current on this
        // thread. Calling eglMakeCurrent(NO_CONTEXT) while another context is
        // current would accidentally detach that unrelated context.
        if (context_thread_set && context_thread == std::this_thread::get_id() &&
            eglGetCurrentContext() == context) {
            eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        }
        if (surface != EGL_NO_SURFACE) eglDestroySurface(display, surface);
        if (context != EGL_NO_CONTEXT) eglDestroyContext(display, context);
        eglTerminate(display);
    }
    if (native_window) ANativeWindow_release(native_window);
    display = EGL_NO_DISPLAY;
    config = nullptr;
    context = EGL_NO_CONTEXT;
    surface = EGL_NO_SURFACE;
    native_window = nullptr;
    surface_width = surface_height = refresh_hz = 0;
    context_thread = std::thread::id{};
    context_thread_set = false;
}

}  // namespace

bool create(ANativeWindow* window) {
    std::lock_guard<std::mutex> lock(state_mutex);
    const std::thread::id caller = std::this_thread::get_id();
    // sa_modern's platform hook can request a GL context after the Android
    // host has already created it. Reuse the live context for the same window;
    // destroying/recreating it here invalidates RenderWare's active context.
    if (display != EGL_NO_DISPLAY && context != EGL_NO_CONTEXT &&
        surface != EGL_NO_SURFACE && native_window == window) {
        if (context_thread_set && context_thread != caller) {
            std::snprintf(error_text, sizeof(error_text),
                          "EGL context is current on another thread");
            return false;
        }
        if (eglMakeCurrent(display, surface, surface, context)) {
            context_thread = caller;
            context_thread_set = true;
            std::snprintf(error_text, sizeof(error_text),
                          "EGL ES3 context reused for upstream platform request");
            return true;
        }
        set_error("eglMakeCurrent(reuse)");
        return false;
    }
    if (context_thread_set && context_thread != caller) {
        std::snprintf(error_text, sizeof(error_text), "EGL create must run on the context owner thread");
        return false;
    }
    reset_locked();
    if (!window) {
        std::snprintf(error_text, sizeof(error_text), "no Android native window");
        return false;
    }
    ANativeWindow_acquire(window);
    native_window = window;

    context_thread = std::this_thread::get_id();
    context_thread_set = true;
    display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY || !eglInitialize(display, nullptr, nullptr)) {
        set_error("eglInitialize");
        reset_locked();
        return false;
    }
    // EGL has a per-thread client API binding. Bind GLES explicitly instead
    // of relying on the implementation's default API selection.
    if (!eglBindAPI(EGL_OPENGL_ES_API)) {
        set_error("eglBindAPI(EGL_OPENGL_ES_API)");
        reset_locked();
        return false;
    }

    EGLint count = 0;
    // The pinned RenderWare GLES backend calls glBlitFramebuffer, which is core ES 3.0.
    // Do not accept an ES2-only config: it creates a surface but cannot present game frames.
    const EGLint rgba_depth24[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8, EGL_NONE
    };
    const EGLint rgba_depth16_stencil8[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 16, EGL_STENCIL_SIZE, 8, EGL_NONE
    };
    const EGLint rgba_depth16[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 16, EGL_STENCIL_SIZE, 0, EGL_NONE
    };
    const EGLint rgba_no_depth[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 0, EGL_STENCIL_SIZE, 0, EGL_NONE
    };
    const EGLint rgb565_depth16[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 5, EGL_GREEN_SIZE, 6, EGL_BLUE_SIZE, 5, EGL_ALPHA_SIZE, 0,
        EGL_DEPTH_SIZE, 16, EGL_STENCIL_SIZE, 0, EGL_NONE
    };
    auto choose_config = [&](const EGLint* attributes) {
        count = 0;
        config = nullptr;
        return eglChooseConfig(display, attributes, &config, 1, &count) == EGL_TRUE && count > 0;
    };
    if (!choose_config(rgba_depth24) &&
        !choose_config(rgba_depth16_stencil8) &&
        !choose_config(rgba_depth16) &&
        !choose_config(rgba_no_depth) &&
        !choose_config(rgb565_depth16)) {
        std::snprintf(error_text, sizeof(error_text),
                      "No compatible EGL ES3 window config (RenderWare requires glBlitFramebuffer)");
        reset_locked();
        return false;
    }

    EGLint visual = 0;
    if (!eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &visual)) {
        set_error("eglGetConfigAttrib");
        reset_locked();
        return false;
    }
    const int geometry_result = ANativeWindow_setBuffersGeometry(window, 0, 0, visual);
    if (geometry_result != 0) {
        std::snprintf(error_text, sizeof(error_text),
                      "ANativeWindow_setBuffersGeometry failed (%d) for EGL visual 0x%x",
                      geometry_result, static_cast<unsigned>(visual));
        reset_locked();
        return false;
    }

    // ES2 is insufficient for the renderer's framebuffer resolve path.
    const EGLint context_attr_es3[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, context_attr_es3);
    if (context == EGL_NO_CONTEXT) {
        set_error("eglCreateContext(ES3 required)");
        reset_locked();
        return false;
    }
    EGLint client_version = 0;
    if (!eglQueryContext(display, context, EGL_CONTEXT_CLIENT_VERSION, &client_version) ||
        client_version < 3) {
        std::snprintf(error_text, sizeof(error_text),
                      "OpenGL ES 3.0 required by RenderWare; EGL context version is %d",
                      static_cast<int>(client_version));
        reset_locked();
        return false;
    }

    surface = eglCreateWindowSurface(display, config, window, nullptr);
    if (surface == EGL_NO_SURFACE) {
        set_error("eglCreateWindowSurface");
        reset_locked();
        return false;
    }
    if (!eglMakeCurrent(display, surface, surface, context)) {
        set_error("eglMakeCurrent");
        reset_locked();
        return false;
    }

    EGLint w = 0, h = 0;
    if (!eglQuerySurface(display, surface, EGL_WIDTH, &w) ||
        !eglQuerySurface(display, surface, EGL_HEIGHT, &h)) {
        set_error("eglQuerySurface(EGL_WIDTH/EGL_HEIGHT)");
        reset_locked();
        return false;
    }
    if (w <= 0 || h <= 0) {
        std::snprintf(error_text, sizeof(error_text),
                      "EGL window surface has invalid drawable size %dx%d",
                      static_cast<int>(w), static_cast<int>(h));
        reset_locked();
        return false;
    }
    if (eglGetCurrentContext() != context ||
        eglGetCurrentSurface(EGL_DRAW) != surface ||
        eglGetCurrentSurface(EGL_READ) != surface) {
        std::snprintf(error_text, sizeof(error_text),
                      "EGL context or draw/read surface was not bound after eglMakeCurrent");
        reset_locked();
        return false;
    }
    surface_width = static_cast<int>(w);
    surface_height = static_cast<int>(h);
    refresh_hz = 0; // Android display refresh is supplied by the Java host.
    std::snprintf(error_text, sizeof(error_text),
                  "EGL ES3 context ready; window=%dx%d visual=0x%x",
                  surface_width, surface_height, static_cast<unsigned>(visual));
    return true;
}

bool make_current(bool current) {
    std::lock_guard<std::mutex> lock(state_mutex);
    if (display == EGL_NO_DISPLAY || context == EGL_NO_CONTEXT) {
        std::snprintf(error_text, sizeof(error_text), "EGL context is not created");
        return false;
    }

    const std::thread::id caller = std::this_thread::get_id();
    if (current) {
        if (context_thread_set && context_thread != caller) {
            std::snprintf(error_text, sizeof(error_text), "EGL context is still current on another thread");
            return false;
        }
        // EGL's client API binding is thread-local. RenderQueue moves the GL
        // context from the game thread to its dedicated graphics thread, so
        // bind OpenGL ES again on that destination thread before eglMakeCurrent.
        if (!eglBindAPI(EGL_OPENGL_ES_API)) {
            set_error("eglBindAPI(EGL_OPENGL_ES_API) on render thread");
            return false;
        }
        if (!eglMakeCurrent(display, surface, surface, context)) {
            set_error("eglMakeCurrent");
            return false;
        }
        if (eglGetCurrentContext() != context ||
            eglGetCurrentSurface(EGL_DRAW) != surface ||
            eglGetCurrentSurface(EGL_READ) != surface) {
            std::snprintf(error_text, sizeof(error_text),
                          "eglMakeCurrent returned success but the expected context/surfaces are not current");
            return false;
        }
        // RenderWare's RenderQueue explicitly releases the context on its creator
        // thread before its graphics thread takes ownership.
        context_thread = caller;
        context_thread_set = true;
        return true;
    }

    if (!context_thread_set) return true;
    if (context_thread != caller) {
        std::snprintf(error_text, sizeof(error_text), "EGL unbind called from non-owner thread");
        return false;
    }
    if (eglGetCurrentContext() != context) {
        std::snprintf(error_text, sizeof(error_text),
                      "EGL unbind requested on owner thread, but this context is not current");
        return false;
    }
    if (!eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT)) {
        set_error("eglMakeCurrent(unbind)");
        return false;
    }
    context_thread = std::thread::id{};
    context_thread_set = false;
    return true;
}

bool swap(bool vsync) {
    std::lock_guard<std::mutex> lock(state_mutex);
    if (display == EGL_NO_DISPLAY || surface == EGL_NO_SURFACE) return false;
    if (!context_thread_set || context_thread != std::this_thread::get_id()) {
        std::snprintf(error_text, sizeof(error_text), "EGL swap called from non-owner thread");
        return false;
    }
    if (eglGetCurrentContext() != context ||
        eglGetCurrentSurface(EGL_DRAW) != surface) {
        std::snprintf(error_text, sizeof(error_text),
                      "EGL swap rejected: expected context/draw surface is not current");
        return false;
    }
    if (eglSwapInterval(display, vsync ? 1 : 0) != EGL_TRUE) {
        // Some Android drivers reject a requested interval while still
        // supporting buffer swaps. Keep presenting and report the condition.
        set_error("eglSwapInterval");
    }
    if (!eglSwapBuffers(display, surface)) {
        set_error("eglSwapBuffers");
        return false;
    }
    return true;
}

void drawable_size(int* width, int* height) {
    std::lock_guard<std::mutex> lock(state_mutex);
    if (width) *width = surface_width;
    if (height) *height = surface_height;
    if (display != EGL_NO_DISPLAY && surface != EGL_NO_SURFACE) {
        EGLint w = 0, h = 0;
        if (eglQuerySurface(display, surface, EGL_WIDTH, &w) &&
            eglQuerySurface(display, surface, EGL_HEIGHT, &h)) {
            surface_width = std::max(0, static_cast<int>(w));
            surface_height = std::max(0, static_cast<int>(h));
            if (width) *width = surface_width;
            if (height) *height = surface_height;
        }
    }
}

void* get_proc_address(const char* name) {
    if (!name) return nullptr;
    std::lock_guard<std::mutex> lock(state_mutex);
    // EGL implementations are not required to expose every core GLES symbol
    // through eglGetProcAddress on every driver. Resolve extensions through EGL
    // first, then core entry points from Android's GLES shared libraries.
    if (void* proc = reinterpret_cast<void*>(eglGetProcAddress(name))) return proc;
    static void* gles3 = dlopen("libGLESv3.so", RTLD_NOW | RTLD_LOCAL);
    static void* gles2 = dlopen("libGLESv2.so", RTLD_NOW | RTLD_LOCAL);
    if (gles3) {
        if (void* proc = dlsym(gles3, name)) return proc;
    }
    if (gles2) {
        if (void* proc = dlsym(gles2, name)) return proc;
    }
    return nullptr;
}

int refresh_rate_hz() {
    std::lock_guard<std::mutex> lock(state_mutex);
    return refresh_hz;
}

bool destroy() {
    std::lock_guard<std::mutex> lock(state_mutex);
    if (context_thread_set && context_thread != std::this_thread::get_id()) {
        std::snprintf(error_text, sizeof(error_text), "EGL destroy rejected: call from context owner thread");
        return false;
    }
    reset_locked();
    std::snprintf(error_text, sizeof(error_text), "EGL resources destroyed");
    return true;
}

const char* last_error() {
    thread_local char copy[192];
    std::lock_guard<std::mutex> lock(state_mutex);
    std::snprintf(copy, sizeof(copy), "%s", error_text);
    return copy;
}

bool ready() {
    std::lock_guard<std::mutex> lock(state_mutex);
    return display != EGL_NO_DISPLAY && context != EGL_NO_CONTEXT &&
           surface != EGL_NO_SURFACE;
}

}  // namespace gtasan::android_egl
