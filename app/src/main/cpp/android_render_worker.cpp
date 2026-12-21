#include "android_render_worker.h"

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

GLuint compile_shader(GLenum type, const char* source) {
    const GLuint shader = glCreateShader(type);
    if (!shader) return 0;
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        if (length > 1) {
            char* log = new char[static_cast<std::size_t>(length)];
            glGetShaderInfoLog(shader, length, nullptr, log);
            __android_log_print(ANDROID_LOG_ERROR, kTag, "Shader compile failed: %s", log);
            delete[] log;
        }
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint create_scene_program() {
    static const char* vertex_source =
        "attribute vec3 aPosition;\n"
        "attribute vec3 aColor;\n"
        "uniform float uAngle;\n"
        "varying vec3 vColor;\n"
        "void main() {\n"
        "  float c = cos(uAngle); float s = sin(uAngle);\n"
        "  vec3 p = aPosition;\n"
        "  float x = p.x * c - p.z * s;\n"
        "  float z = p.x * s + p.z * c;\n"
        "  float y = p.y * cos(uAngle * 0.55) - z * sin(uAngle * 0.55);\n"
        "  gl_Position = vec4(x, y, z * 0.45, 1.0);\n"
        "  vColor = aColor;\n"
        "}\n";
    static const char* fragment_source =
        "precision mediump float;\n"
        "varying vec3 vColor;\n"
        "void main() { gl_FragColor = vec4(vColor, 1.0); }\n";

    const GLuint vertex = compile_shader(GL_VERTEX_SHADER, vertex_source);
    const GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, fragment_source);
    if (!vertex || !fragment) {
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        return 0;
    }
    const GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glBindAttribLocation(program, 0, "aPosition");
    glBindAttribLocation(program, 1, "aColor");
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        if (length > 1) {
            char* log = new char[static_cast<std::size_t>(length)];
            glGetProgramInfoLog(program, length, nullptr, log);
            __android_log_print(ANDROID_LOG_ERROR, kTag, "Program link failed: %s", log);
            delete[] log;
        }
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

void render_loop() {
    engine_runtime::on_host_ready();
    android_host::set_render_stats(0, 0, 0);
    bool egl_ready = false;
    GLuint scene_program = 0;
    std::uint64_t active_generation = 0;
    const auto start_time = std::chrono::steady_clock::now();
    auto fps_window_start = start_time;
    int frames_in_window = 0;
    auto previous_frame_time = start_time;

    // Four triangular faces form a small rotating pyramid.
    static const GLfloat vertices[] = {
         0.00f,  0.62f,  0.00f,  0.95f, 0.72f, 0.28f,
        -0.52f, -0.35f,  0.42f,  0.90f, 0.28f, 0.20f,
         0.52f, -0.35f,  0.42f,  1.00f, 0.52f, 0.18f,

         0.00f,  0.62f,  0.00f,  0.95f, 0.72f, 0.28f,
         0.52f, -0.35f,  0.42f,  0.20f, 0.78f, 0.92f,
         0.00f, -0.35f, -0.55f,  0.12f, 0.42f, 0.86f,

         0.00f,  0.62f,  0.00f,  0.95f, 0.72f, 0.28f,
         0.00f, -0.35f, -0.55f,  0.28f, 0.78f, 0.48f,
        -0.52f, -0.35f,  0.42f,  0.18f, 0.62f, 0.34f,

        -0.52f, -0.35f,  0.42f,  0.12f, 0.52f, 0.82f,
         0.00f, -0.35f, -0.55f,  0.18f, 0.68f, 0.94f,
         0.52f, -0.35f,  0.42f,  0.24f, 0.82f, 0.96f
    };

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
                if (scene_program) glDeleteProgram(scene_program);
                scene_program = 0;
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
            if (scene_program) glDeleteProgram(scene_program);
            scene_program = 0;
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
            ANativeWindow_release(window);
            if (!created) {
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
            scene_program = create_scene_program();
            if (!scene_program) {
                __android_log_print(ANDROID_LOG_ERROR, kTag, "Native GLES2 scene shader unavailable");
            }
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
            engine_runtime::on_surface_ready(surface_width, surface_height);
        }

        int width = 0;
        int height = 0;
        android_egl::drawable_size(&width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.025f, 0.045f, 0.085f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (scene_program) {
            const float elapsed = std::chrono::duration<float>(
                std::chrono::steady_clock::now() - start_time).count();
            glUseProgram(scene_program);
            glUniform1f(glGetUniformLocation(scene_program, "uAngle"), elapsed * 0.8f);
            glEnableVertexAttribArray(0);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), vertices);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), vertices + 3);
            glDrawArrays(GL_TRIANGLES, 0, 12);
            glDisableVertexAttribArray(0);
            glDisableVertexAttribArray(1);
            glUseProgram(0);
        }

        if (!android_egl::swap(true)) {
            engine_runtime::on_surface_lost();
            if (scene_program) glDeleteProgram(scene_program);
            scene_program = 0;
            android_egl::destroy();
            android_host::set_gl_context_ready(false);
            egl_ready = false;
            active_generation = 0;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        } else {
            const auto frame_now = std::chrono::steady_clock::now();
            const float delta_seconds = std::chrono::duration<float>(frame_now - previous_frame_time).count();
            previous_frame_time = frame_now;
            engine_runtime::on_frame(delta_seconds);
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
    if (scene_program) glDeleteProgram(scene_program);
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
