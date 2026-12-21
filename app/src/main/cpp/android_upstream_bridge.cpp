#include "android_egl.h"
#include "android_host.h"

#include <rwcore.h>
#include <rpworld.h>
#include <GLES2/gl2.h>

#include <cstdio>
#include <cstring>
#include <string>

namespace {
std::string cache_path;
std::string start_path = "/";

void ensure_paths() {
    if (!cache_path.empty()) return;
    cache_path = "/data/local/tmp/gtasan-cache";
}
}

bool PortWindowCreateGLContext() {
    ANativeWindow* window = gtasan::android_host::acquire_surface();
    if (!window) return false;
    const bool ok = gtasan::android_egl::create(window);
    ANativeWindow_release(window);
    return ok;
}
void PortWindowGLMakeCurrent(bool current) { gtasan::android_egl::make_current(current); }
void PortWindowGetDrawableSize(int* width, int* height) { gtasan::android_egl::drawable_size(width, height); }
void* PortWindowGLGetProcAddress(const char* name) { return gtasan::android_egl::get_proc_address(name); }
void PortWindowSwap(bool vsync) { gtasan::android_egl::swap(vsync); }
const char* PortWindowLastError() { return gtasan::android_egl::last_error(); }
void PortWindowKeepAlive(const char*) {}
bool PortTakeScreenshotRequest(char*, unsigned) { return false; }
const char* PortStartDirectory() { return start_path.c_str(); }
const char* PortCacheDirectory() { ensure_paths(); return cache_path.c_str(); }
bool PortDeviceSystem(RwInt32, void*, void*, RwInt32, RwBool* result) {
    if (result) *result = FALSE;
    return false;
}

bool portRateTrace = false;
unsigned long long portRateQueueWait = 0;
unsigned portRateQueueFlushes = 0;
unsigned portRateQueueFinishes = 0;
void PortWaitNote(const char*, const void*) {}

void _rpDestroyPlatformWorldSectorPipelines() {
    RpWorldSetDefaultSectorPipeline(nullptr);
}
void _rpDestroyPlatformAtomicPipelines() {
    RpAtomicSetDefaultPipeline(nullptr);
}
