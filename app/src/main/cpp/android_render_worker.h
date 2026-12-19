#pragma once

namespace gtasan::android_render_worker {

// Starts the dedicated native render thread. Safe to call more than once.
void start();
// Stops and joins the render thread. EGL resources are destroyed by their owner thread.
void stop();

}  // namespace gtasan::android_render_worker
