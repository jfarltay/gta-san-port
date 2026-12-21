#pragma once

#include <android/native_window.h>
#include <EGL/egl.h>

namespace gtasan::android_egl {

// Owns an EGL display/config/context and a reference to the supplied window.
// create() makes the context current on its calling thread.
bool create(ANativeWindow* window);
bool make_current(bool current);
bool swap(bool vsync);
void drawable_size(int* width, int* height);
void* get_proc_address(const char* name);
int refresh_rate_hz();
int client_version_number();
// Must be called on the thread that created the EGL context. Returns false
// without touching EGL resources when called from another thread.
bool destroy();
const char* last_error();
bool ready();

}  // namespace gtasan::android_egl
