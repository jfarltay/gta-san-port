#include "android_host.h"
#include "android_egl.h"
#include "android_render_diagnostics.h"
#include "android_upstream_game.h"
#include "engine_runtime.h"
#include "engine_input.h"
#include "game_data_mount.h"

#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <mutex>

namespace gtasan::android_host {
namespace {
std::atomic<int> width{0};
std::atomic<int> height{0};
std::atomic<int> touch_count{0};
std::atomic<float> move_x{0.0f};
std::atomic<float> move_y{0.0f};
std::atomic<int> buttons{0};
std::atomic<bool> app_resumed{false};
std::atomic<bool> gl_ready{false};
std::atomic<int> render_fps{0};
std::atomic<int> render_width{0};
std::atomic<int> render_height{0};
std::atomic<int> lifecycle_events{0};
std::atomic<std::uint64_t> surface_revision{0};
std::mutex window_mutex;
ANativeWindow* window = nullptr;

void release_window_locked() {
    if (window != nullptr) {
        ANativeWindow_release(window);
        window = nullptr;
    }
    width.store(0);
    height.store(0);
}
}  // namespace

void replace_surface(ANativeWindow* owned_window) {
    std::lock_guard<std::mutex> lock(window_mutex);
    release_window_locked();
    window = owned_window;
    surface_revision.fetch_add(1);
    if (window != nullptr) {
        width.store(ANativeWindow_getWidth(window));
        height.store(ANativeWindow_getHeight(window));
    } else {
        gl_ready.store(false);
    }
}

ANativeWindow* acquire_surface() {
    return acquire_surface(nullptr);
}

ANativeWindow* acquire_surface(std::uint64_t* generation) {
    std::lock_guard<std::mutex> lock(window_mutex);
    if (generation) *generation = surface_revision.load();
    if (window == nullptr) return nullptr;
    ANativeWindow_acquire(window);
    return window;
}

std::uint64_t surface_generation() {
    return surface_revision.load();
}

bool is_resumed() {
    return app_resumed.load();
}

void on_surface_changed(int new_width, int new_height) {
    width.store(new_width);
    height.store(new_height);
}

void on_touch() {
    touch_count.fetch_add(1);
}

void set_virtual_input(float x, float y, int button_mask) {
    const float safe_x = std::isfinite(x) ? std::clamp(x, -1.0f, 1.0f) : 0.0f;
    const float safe_y = std::isfinite(y) ? std::clamp(y, -1.0f, 1.0f) : 0.0f;
    move_x.store(safe_x);
    move_y.store(safe_y);
    buttons.store(button_mask & 0x7fffffff);
    engine_input::update(safe_x, safe_y, button_mask);
}

void on_resume() {
    app_resumed.store(true);
    lifecycle_events.fetch_add(1);
}

void on_pause() {
    app_resumed.store(false);
    gl_ready.store(false);
    move_x.store(0.0f);
    move_y.store(0.0f);
    buttons.store(0);
    engine_input::reset();
    // Keep the SurfaceHolder-owned native window reference across Activity
    // pause/resume. SurfaceView commonly keeps the same Surface alive; clearing
    // it here would leave the resumed render worker with no window because
    // surfaceCreated is not guaranteed to fire again.
    lifecycle_events.fetch_add(1);
}

void set_gl_context_ready(bool ready) {
    gl_ready.store(ready);
    if (!ready) set_render_stats(0, 0, 0);
}

void set_render_stats(int fps, int render_w, int render_h) {
    render_fps.store(fps);
    render_width.store(render_w);
    render_height.store(render_h);
}

void get_status(char* output, unsigned long output_size) {
    if (output == nullptr || output_size == 0) return;
    std::snprintf(output, output_size,
        "ARM64 host | surface=%dx%d | render=%dx%d | LOOP-FPS=%d | touches=%d | input=%.2f,%.2f/%d | app=%s | GL=%s | lifecycle=%d | engine=%s | game-data=%s | data-error=%s | startup=%s | EGL=%s | game=%llu front=%llu play=%llu state=%llu | camera=%llu/%llu begin-fail=%llu null=%llu raster=%llux%llu show=%llu | swap=%llu/%llu fail=%llu | PRESENT-FPS=%llu | game-frame=%lluus | EGL-thread=%llu/%llu fail=%llu",
        width.load(), height.load(), render_width.load(), render_height.load(), render_fps.load(),
        touch_count.load(), move_x.load(), move_y.load(), buttons.load(),
        app_resumed.load() ? "resumed" : "paused",
        gl_ready.load() ? "ready" : "waiting", lifecycle_events.load(), engine_runtime::state_name(),
        game_data_mount::status(), game_data_mount::error().c_str(), android_upstream_game::last_error(), android_egl::last_error(),
        static_cast<unsigned long long>(android_render_diagnostics::read().game_frames),
        static_cast<unsigned long long>(android_render_diagnostics::read().frontend_frames),
        static_cast<unsigned long long>(android_render_diagnostics::read().gameplay_frames),
        static_cast<unsigned long long>(android_render_diagnostics::read().current_game_state),
        static_cast<unsigned long long>(android_render_diagnostics::read().camera_begin_success),
        static_cast<unsigned long long>(android_render_diagnostics::read().camera_begin_calls),
        static_cast<unsigned long long>(android_render_diagnostics::read().camera_begin_failures),
        static_cast<unsigned long long>(android_render_diagnostics::read().camera_null_calls),
        static_cast<unsigned long long>(android_render_diagnostics::read().camera_raster_width),
        static_cast<unsigned long long>(android_render_diagnostics::read().camera_raster_height),
        static_cast<unsigned long long>(android_render_diagnostics::read().camera_show_calls),
        static_cast<unsigned long long>(android_render_diagnostics::read().swap_success),
        static_cast<unsigned long long>(android_render_diagnostics::read().swap_calls),
        static_cast<unsigned long long>(android_render_diagnostics::read().swap_failures),
        static_cast<unsigned long long>(android_render_diagnostics::presented_fps.load(std::memory_order_relaxed)),
        static_cast<unsigned long long>(android_render_diagnostics::game_frame_time_us.load(std::memory_order_relaxed)),
        static_cast<unsigned long long>(android_render_diagnostics::read().context_handoff_success),
        static_cast<unsigned long long>(android_render_diagnostics::read().context_handoff_calls),
        static_cast<unsigned long long>(android_render_diagnostics::read().context_handoff_failures));
}

}  // namespace gtasan::android_host
