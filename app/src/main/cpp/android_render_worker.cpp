#include "android_render_worker.h"

#include "android_egl.h"
#include "android_host.h"

#include <GLES2/gl2.h>
#include <android/native_window.h>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace gtasan::android_render_worker {
namespace {
std::mutex worker_mutex;
std::condition_variable worker_cv;
std::thread worker;
bool stop_requested = false;
bool running = false;

void render_loop() {
    bool egl_ready = false;
    std::uint64_t active_generation = 0;

    for (;;) {
        {
            std::unique_lock<std::mutex> lock(worker_mutex);
            if (worker_cv.wait_for(lock, std::chrono::milliseconds(16), [] {
                    return stop_requested;
                })) {
                break;
            }
        }

        const bool resumed = android_host::is_resumed();
        const std::uint64_t generation = android_host::surface_generation();

        if (!resumed || !android_host::acquire_surface()) {
            if (egl_ready) {
                android_egl::destroy();
                egl_ready = false;
                active_generation = 0;
            }
            continue;
        }

        // acquire_surface() above is only a presence check and returns a reference.
        // Release it immediately; create() acquires its own reference.
        ANativeWindow* probe = android_host::acquire_surface();
        if (probe) ANativeWindow_release(probe);

        if (egl_ready && generation != active_generation) {
            android_egl::destroy();
            egl_ready = false;
            active_generation = 0;
        }

        if (!egl_ready) {
            ANativeWindow* window = android_host::acquire_surface();
            if (!window) continue;
            const bool created = android_egl::create(window);
            ANativeWindow_release(window);
            if (!created) {
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                continue;
            }
            egl_ready = true;
            active_generation = generation;
        }

        int width = 0;
        int height = 0;
        android_egl::drawable_size(&width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.035f, 0.055f, 0.095f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (!android_egl::swap(true)) {
            android_egl::destroy();
            egl_ready = false;
            active_generation = 0;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }

    if (egl_ready) android_egl::destroy();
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
    if (worker.joinable() && worker.get_id() != std::this_thread::get_id()) {
        worker.join();
    }
}

}  // namespace gtasan::android_render_worker
