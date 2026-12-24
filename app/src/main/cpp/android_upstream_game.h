#pragma once

#include <android/native_window.h>

namespace gtasan::android_upstream_game {

// Starts the pinned sa_modern game through its real RenderWare and Game Core
// initialization path. The caller must own the Android render thread and pass
// a live ANativeWindow reference for EGL surface creation.

bool initialize(ANativeWindow* window, int width, int height);
bool frame();
void shutdown();
const char* last_error();
// Converts an unexpected C++ exception at the Android thread boundary into a
// persistent startup error instead of allowing std::terminate to close the app.
void report_exception(const char* stage, const char* detail);

}  // namespace gtasan::android_upstream_game
