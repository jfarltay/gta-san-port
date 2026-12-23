#pragma once

#include <android/native_window.h>
#include <cstdint>

namespace gtasan::android_host {

// Takes ownership of the ANativeWindow reference returned by
// ANativeWindow_fromSurface. Replacing or clearing the surface releases the
// previous reference.
void replace_surface(ANativeWindow* owned_window);
// Returns an independently acquired reference; caller must release it.
ANativeWindow* acquire_surface();
// Acquires the active window and captures its generation atomically.
ANativeWindow* acquire_surface(std::uint64_t* generation);
std::uint64_t surface_generation();
bool is_resumed();
void on_surface_changed(int width, int height);
void on_touch();
void set_virtual_input(float x, float y, int buttons);
void on_resume();
void on_pause();
void set_gl_context_ready(bool ready);
void set_render_stats(int fps, int width, int height);

// Diagnostic only: this reports Android host state, not engine readiness.
void get_status(char* output, unsigned long output_size);

}  // namespace gtasan::android_host
