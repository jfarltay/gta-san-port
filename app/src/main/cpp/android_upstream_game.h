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

}  // namespace gtasan::android_upstream_game
