#include "android_egl.h"
#include "android_platform_services.h"
#include "android_host.h"

#include <rwcore.h>
#include <rpworld.h>

#include <string>

namespace {
std::string user_path;
}

bool PortWindowCreateGLContext() {
    ANativeWindow* window = gtasan::android_host::acquire_surface();
    if (!window) return false;
    const bool ok = gtasan::android_egl::create(window);
    ANativeWindow_release(window);
    return ok;
}
void PortWindowSetTitle(const char*) {}
void PortWindowGLMakeCurrent(bool current) { gtasan::android_egl::make_current(current); }
void PortWindowGetDrawableSize(int* width, int* height) { gtasan::android_egl::drawable_size(width, height); }
void* PortWindowGLGetProcAddress(const char* name) { return gtasan::android_egl::get_proc_address(name); }
void PortWindowSwap(bool vsync) { gtasan::android_egl::swap(vsync); }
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
