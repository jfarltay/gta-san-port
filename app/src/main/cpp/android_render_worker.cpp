#include "android_render_worker.h"

#include "android_egl.h"
#include "android_host.h"
#include "android_upstream_game.h"
#include "engine_runtime.h"
#include "engine_graphics_config.h"
#include "android_render_diagnostics.h"

#include <android/log.h>
#include <android/native_window.h>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <exception>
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
    bool game_ready = false;
    std::uint64_t active_generation = 0;
    auto fps_window_start = std::chrono::steady_clock::now();
    int frames_in_window = 0;
    std::uint64_t previous_presented_frames =
        android_render_diagnostics::swap_success.load(std::memory_order_relaxed);
    auto previous_frame_time = fps_window_start;

    for (;;) {
        {
            std::unique_lock<std::mutex> lock(worker_mutex);
            const int fps = engine_graphics_config::get().fps_cap;
            if (worker_cv.wait_for(lock, std::chrono::milliseconds(1000 / (fps > 0 ? fps : 60)), [] {
                    return stop_requested;
                })) break;
        }

        const bool resumed = android_host::is_resumed();
        std::uint64_t generation = 0;
        ANativeWindow* probe = resumed ? android_host::acquire_surface(&generation) : nullptr;
        if (!resumed || !probe) {
            if (probe) ANativeWindow_release(probe);
            if (game_ready) {
                android_upstream_game::shutdown();
                game_ready = false;
                active_generation = 0;
                engine_runtime::on_surface_lost();
                android_host::set_gl_context_ready(false);
            }
            continue;
        }

        int width = ANativeWindow_getWidth(probe);
        int height = ANativeWindow_getHeight(probe);

        if (game_ready && generation != active_generation) {
            // Keep probe alive: it is the new surface and is passed to initialize below.
            android_upstream_game::shutdown();
            game_ready = false;
            active_generation = 0;
            engine_runtime::on_surface_lost();
            android_host::set_gl_context_ready(false);
        }

        if (!game_ready) {
            bool initialized = false;
            try {
                initialized = android_upstream_game::initialize(probe, width, height);
            } catch (const std::exception& error) {
                android_upstream_game::report_exception("Exception during Game Core initialization", error.what());
                __android_log_print(ANDROID_LOG_FATAL, kTag, "Game Core initialization exception: %s", error.what());
                {
                    std::lock_guard<std::mutex> lock(worker_mutex);
                    stop_requested = true;
                }
                ANativeWindow_release(probe);
                break;
            } catch (...) {
                android_upstream_game::report_exception("Unknown exception during Game Core initialization", "non-standard C++ exception");
                __android_log_print(ANDROID_LOG_FATAL, kTag, "Unknown Game Core initialization exception");
                {
                    std::lock_guard<std::mutex> lock(worker_mutex);
                    stop_requested = true;
                }
                ANativeWindow_release(probe);
                break;
            }
            if (!initialized) {
                __android_log_print(ANDROID_LOG_ERROR, kTag, "Game Core start deferred: %s",
                                    android_upstream_game::last_error());
                ANativeWindow_release(probe);
                android_host::set_render_stats(0, width, height);
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                continue;
            }
            ANativeWindow_release(probe);
            game_ready = true;
            active_generation = generation;
            android_host::set_gl_context_ready(true);
            engine_runtime::on_surface_ready(width, height);
            fps_window_start = std::chrono::steady_clock::now();
            previous_frame_time = fps_window_start;
            frames_in_window = 0;
        }

        const auto game_frame_start = std::chrono::steady_clock::now();
        bool frame_ok = false;
        try {
            frame_ok = android_upstream_game::frame();
        } catch (const std::exception& error) {
            android_upstream_game::report_exception("Exception during GTA frame", error.what());
            __android_log_print(ANDROID_LOG_FATAL, kTag, "GTA frame exception: %s", error.what());
            {
                std::lock_guard<std::mutex> lock(worker_mutex);
                stop_requested = true;
            }
            break;
        } catch (...) {
            android_upstream_game::report_exception("Unknown exception during GTA frame", "non-standard C++ exception");
            __android_log_print(ANDROID_LOG_FATAL, kTag, "Unknown GTA frame exception");
            {
                std::lock_guard<std::mutex> lock(worker_mutex);
                stop_requested = true;
            }
            break;
        }
        if (!frame_ok) {
            __android_log_print(ANDROID_LOG_ERROR, kTag, "Upstream game frame failed: %s",
                                android_upstream_game::last_error());
            android_upstream_game::shutdown();
            game_ready = false;
            active_generation = 0;
            engine_runtime::on_surface_lost();
            android_host::set_gl_context_ready(false);
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        const auto frame_now = std::chrono::steady_clock::now();
        android_render_diagnostics::game_frame_time_us.store(
            static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
                frame_now - game_frame_start).count()),
            std::memory_order_relaxed);
        const float delta_seconds = std::chrono::duration<float>(frame_now - previous_frame_time).count();
        previous_frame_time = frame_now;
        engine_runtime::on_frame(delta_seconds);
        ++frames_in_window;

        const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            frame_now - fps_window_start).count();
        if (elapsed_ms >= 1000) {
            int render_width = 0;
            int render_height = 0;
            android_egl::drawable_size(&render_width, &render_height);
            const std::uint64_t presented_now =
                android_render_diagnostics::swap_success.load(std::memory_order_relaxed);
            android_render_diagnostics::presented_fps.store(
                presented_now >= previous_presented_frames
                    ? presented_now - previous_presented_frames : 0,
                std::memory_order_relaxed);
            previous_presented_frames = presented_now;
            android_host::set_render_stats(
                static_cast<int>((frames_in_window * 1000LL) / elapsed_ms),
                render_width, render_height);
            frames_in_window = 0;
            fps_window_start = frame_now;
        }

        // The frame interval is already enforced by the condition-variable
        // wait at the top of the loop. Sleeping for another full frame here
        // double-throttled the renderer (e.g. a 60 FPS cap became ~30 FPS).
    }

    if (game_ready) android_upstream_game::shutdown();
    engine_runtime::shutdown();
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
