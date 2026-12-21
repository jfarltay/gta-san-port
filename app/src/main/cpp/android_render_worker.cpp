#include "android_render_worker.h"
#include "android_game_lifecycle.h"

#include "android_egl.h"
#include "android_gles_caps.h"
#include "android_host.h"
#include "engine_runtime.h"
#include "engine_graphics_config.h"

#include <GLES2/gl2.h>
#include <android/log.h>
#include <android/native_window.h>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace gtasan::android_render_worker {
namespace {
constexpr const char* kTag = "GTASAN_Render";
std::mutex worker_mutex;
std::condition_variable worker_cv;
std::thread worker;
bool stop_requested = false;
bool running = false;

void render_loop() {
    engine_runtime::on_host_ready();
    android_host::set_render_stats(0, 0, 0);
    bool egl_ready = false;
    std::uint64_t active_generation = 0;
    const auto start_time = std::chrono::steady_clock::now();
    auto fps_window_start = start_time;
    int frames_in_window = 0;
    auto previous_frame_time = start_time;

    for (;;) {
        {
            std::unique_lock<std::mutex> lock(worker_mutex);
            if (worker_cv.wait_for(lock, std::chrono::milliseconds(1000 / engine_graphics_config::get().fps_cap), [] {
                    return stop_requested;
                })) break;
        }

        const bool resumed = android_host::is_resumed();
        const std::uint64_t generation = android_host::surface_generation();
        ANativeWindow* probe = resumed ? android_host::acquire_surface() : nullptr;
        if (!resumed || !probe) {
            if (probe) ANativeWindow_release(probe);
            if (egl_ready) {
                engine_runtime::on_surface_lost();
                android_egl::destroy();
                android_host::set_gl_context_ready(false);
                egl_ready = false;
                active_generation = 0;
            }
            continue;
        }
        ANativeWindow_release(probe);

        if (egl_ready && generation != active_generation) {
            engine_runtime::on_surface_lost();
            android_egl::destroy();
            android_host::set_gl_context_ready(false);
            egl_ready = false;
            active_generation = 0;
        }

        if (!egl_ready) {
            ANativeWindow* window = android_host::acquire_surface();
            if (!window) continue;
            const bool created = android_egl::create(window);
            if (!created) {
                ANativeWindow_release(window);
                android_host::set_render_stats(0, 0, 0);
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                continue;
            }
            const auto caps = android_gles_caps::query_current_context();
            const auto* gl_vendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
            const auto* gl_renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
            __android_log_print(ANDROID_LOG_INFO, kTag,
                "EGL client=ES%d | GL=%s | vendor=%s | renderer=%s",
                android_egl::client_version_number(), glGetString(GL_VERSION),
                gl_vendor ? gl_vendor : "unknown", gl_renderer ? gl_renderer : "unknown");
            __android_log_print(ANDROID_LOG_INFO, kTag,
                "GLES %d.%d | texture=%d | renderbuffer=%d | samples=%d | blit=%s | ETC2=%s | DXT1=%s | S3TC=%s | ASTC=%s | Aniso=%s",
                caps.es_major, caps.es_minor, caps.max_texture_size, caps.max_renderbuffer_size,
                caps.max_samples, caps.framebuffer_blit ? "yes" : "no", caps.etc2 ? "yes" : "no",
                caps.dxt1 ? "yes" : "no", caps.s3tc ? "yes" : "no",
                caps.astc_ldr ? "yes" : "no", caps.anisotropic_filtering ? "yes" : "no");
            __android_log_print(ANDROID_LOG_INFO, kTag,
                "Android graphics host ready; GTA game runtime is not linked yet");
            egl_ready = true;
            android_host::set_gl_context_ready(true);
            active_generation = generation;
            frames_in_window = 0;
            fps_window_start = std::chrono::steady_clock::now();
            previous_frame_time = fps_window_start;
            glEnable(GL_DEPTH_TEST);
            int surface_width = 0;
            int surface_height = 0;
            android_egl::drawable_size(&surface_width, &surface_height);
            engine_runtime::on_surface_ready(surface_width, surface_height, window);
            ANativeWindow_release(window);
        }

        int width = 0;
        int height = 0;
        android_egl::drawable_size(&width, &height);
        // Before RenderWare takes ownership, the Android host presents a
        // cleared diagnostic frame. Once the upstream lifecycle is running,
        // its RenderQueue thread owns EGL and PortWindowSwap performs present;
        // the host must not issue GL calls or a second eglSwapBuffers.
        const bool upstream_renderer_active =
            android_game_lifecycle::state() == android_game_lifecycle::State::kRunning;
        if (!upstream_renderer_active) {
            glViewport(0, 0, width, height);
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }
        const auto frame_now = std::chrono::steady_clock::now();
        const float delta_seconds = std::chrono::duration<float>(frame_now - previous_frame_time).count();
        previous_frame_time = frame_now;
        engine_runtime::on_frame(delta_seconds);

        const bool renderer_owns_present =
            android_game_lifecycle::state() == android_game_lifecycle::State::kRunning;
        const bool presented = renderer_owns_present || android_egl::swap(true);
        if (!presented) {
            engine_runtime::on_surface_lost();
            android_egl::destroy();
            android_host::set_gl_context_ready(false);
            egl_ready = false;
            active_generation = 0;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        } else {
            ++frames_in_window;
            const auto now = std::chrono::steady_clock::now();
            const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - fps_window_start).count();
            if (elapsed_ms >= 1000) {
                int render_width = 0;
                int render_height = 0;
                android_egl::drawable_size(&render_width, &render_height);
                android_host::set_render_stats(
                    static_cast<int>((frames_in_window * 1000LL) / elapsed_ms),
                    render_width, render_height);
                frames_in_window = 0;
                fps_window_start = now;
            }
        }
    }

    engine_runtime::shutdown();
    if (egl_ready) android_egl::destroy();
    android_host::set_gl_context_ready(false);
    android_host::set_render_stats(0, 0, 0);
    {
        std::lock_guard<std::mutex> lock(worker_mutex);
        running = false;
        stop_requested = false;
    }
    worker_cv.notify_all();
}

}  // namespace

void start() {
    std::lock_guard<std::mutex> lock(worker_mutex);
    if (running) return;
    if (worker.joinable()) worker.join();
    stop_requested = false;
    running = true;
    worker = std::thread(render_loop);
}

void stop() {
    {
        std::lock_guard<std::mutex> lock(worker_mutex);
        if (!running && !worker.joinable()) return;
        stop_requested = true;
    }
    worker_cv.notify_all();
    if (worker.joinable() && worker.get_id() != std::this_thread::get_id()) worker.join();
}

}  // namespace gtasan::android_render_worker
