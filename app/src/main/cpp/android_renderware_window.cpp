// Android window-system adapter for the pinned sa_modern RenderWare GLES backend.
// The Java/NativeActivity host owns ANativeWindow and EGL; this file only
// exposes that already-created surface through the upstream PortWindow ABI.
#include "android_egl.h"

#include <android/log.h>
#include <EGL/egl.h>
#include <cstdio>

#include "platform.h"

namespace {
constexpr const char* kTag = "GTASAN_RWWindow";
}

bool PortWindowCreateGLContext() {
    if (gtasan::android_egl::ready()) return true;
    __android_log_print(ANDROID_LOG_ERROR, kTag,
        "RenderWare requested GL context before Android EGL host was ready");
    return false;
}

void PortWindowGLMakeCurrent(bool current) {
    if (!gtasan::android_egl::make_current(current)) {
        __android_log_print(ANDROID_LOG_ERROR, kTag,
            "EGL context handoff failed: %s", gtasan::android_egl::last_error());
    }
}

void PortWindowGetDrawableSize(int* width, int* height) {
    gtasan::android_egl::drawable_size(width, height);
}

void* PortWindowGLGetProcAddress(const char* name) {
    return gtasan::android_egl::get_proc_address(name);
}

void PortWindowSwap(bool vsync) {
    if (!gtasan::android_egl::swap(vsync)) {
        __android_log_print(ANDROID_LOG_ERROR, kTag,
            "EGL present failed: %s", gtasan::android_egl::last_error());
    }
}

int PortWindowRefreshRate() {
    return gtasan::android_egl::refresh_rate_hz();
}

const char* PortWindowLastError() {
    return gtasan::android_egl::last_error();
}

bool PortWindowIsHeadless() {
    return false;
}

// GLES2 is the only Android window backend; Vulkan/Metal window selection is ignored.
void PortWindowUseVulkan(bool) {}
void PortWindowUseMetal(bool) {}
void* PortWindowMetalLayer() { return nullptr; }

// The Android activity owns window lifetime and event delivery. These entry
// points are intentionally inert: upstream must not create an SDL/desktop
// window or poll a second event loop on Android.
bool PortWindowInitialise() { return gtasan::android_egl::ready(); }
void PortWindowShutdown() {}
void* PortWindowCreate(const char*, int, int, bool) { return nullptr; }
void PortWindowDestroy() {}
void PortWindowShow() {}
void PortWindowSetTitle(const char*) {}
void PortWindowSetVideoMode(const PortVideoMode&) {}
int PortWindowGetVideoModes(PortVideoMode*, int) { return 0; }
bool PortWindowGetDesktopSize(int* width, int* height) {
    gtasan::android_egl::drawable_size(width, height);
    return width && height && *width > 0 && *height > 0;
}

// The upstream GL glue calls this while its render queue is waiting; Android's
// host thread already services lifecycle and input events independently.
void PortWindowKeepAlive(const char*) {}

// Android input is delivered by the touch adapter, not a desktop mouse.
// Keep the upstream mouse ABI available without creating a second input path.
void PortWindowWarpMouse(int, int) {}
void PortWindowShowCursor(bool) {}
