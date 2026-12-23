#include "android_egl.h"

#include <EGL/eglext.h>
#ifndef EGL_OPENGL_ES3_BIT_KHR
#define EGL_OPENGL_ES3_BIT_KHR 0x0040
#endif
#include <algorithm>
#include <cstdio>
#include <cstring>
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
        // The caller must have released this context on its owning thread.
        eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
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
                          "EGL ES2 context reused for upstream platform request");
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

    EGLint count = 0;
    const EGLint rgba_depth24[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT | EGL_OPENGL_ES3_BIT_KHR,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8, EGL_NONE
    };
    const EGLint rgba_depth16[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT | EGL_OPENGL_ES3_BIT_KHR,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 16, EGL_STENCIL_SIZE, 0, EGL_NONE
    };
    const EGLint rgb565_depth16[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT | EGL_OPENGL_ES3_BIT_KHR,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 5, EGL_GREEN_SIZE, 6, EGL_BLUE_SIZE, 5, EGL_ALPHA_SIZE, 0,
        EGL_DEPTH_SIZE, 16, EGL_STENCIL_SIZE, 0, EGL_NONE
    };
    const EGLint rgba_depth24_es2[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8, EGL_NONE
    };
    const EGLint rgba_depth16_es2[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 16, EGL_STENCIL_SIZE, 0, EGL_NONE
    };
    const EGLint rgb565_depth16_es2[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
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
        !choose_config(rgba_depth16) &&
        !choose_config(rgb565_depth16) &&
        !choose_config(rgba_depth24_es2) &&
        !choose_config(rgba_depth16_es2) &&
        !choose_config(rgb565_depth16_es2)) {
        std::snprintf(error_text, sizeof(error_text),
                      "No compatible EGL ES2 window config (RGBA8888/RGB565, depth16/24)");
        reset_locked();
        return false;
    }

    EGLint visual = 0;
    if (!eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &visual)) {
        set_error("eglGetConfigAttrib");
        reset_locked();
        return false;
    }
    ANativeWindow_setBuffersGeometry(window, 0, 0, visual);

    // The upstream GLES2 renderer's swap path uses ES3 blit/resolve
    // functions when the driver exposes them. Request ES3 first, while keeping
    // a strict ES2 fallback for older Android GPUs.
    const EGLint context_attr_es3[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, context_attr_es3);
    if (context == EGL_NO_CONTEXT) {
        (void)eglGetError(); // consume ES3 rejection before the ES2 fallback
        const EGLint context_attr_es2[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
        context = eglCreateContext(display, config, EGL_NO_CONTEXT, context_attr_es2);
    }
    if (context == EGL_NO_CONTEXT) {
        set_error("eglCreateContext(ES3 and ES2)");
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
    eglQuerySurface(display, surface, EGL_WIDTH, &w);
    eglQuerySurface(display, surface, EGL_HEIGHT, &h);
    surface_width = std::max(0, static_cast<int>(w));
    surface_height = std::max(0, static_cast<int>(h));
    refresh_hz = 0; // Android display refresh is supplied by the Java host.
    std::snprintf(error_text, sizeof(error_text), "EGL ES2 context ready");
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
        if (!eglMakeCurrent(display, surface, surface, context)) {
            set_error("eglMakeCurrent");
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
    if (!eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT)) {
        set_error("eglMakeCurrent");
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
    eglSwapInterval(display, vsync ? 1 : 0);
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
    return reinterpret_cast<void*>(eglGetProcAddress(name));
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
