#pragma once

namespace gtasan::android_upstream_game {

// Starts the pinned sa_modern game through its real RenderWare and Game Core
// initialization path. The caller must own the Android render thread.
bool initialize(int width, int height);
bool frame();
void shutdown();
const char* last_error();

}  // namespace gtasan::android_upstream_game
