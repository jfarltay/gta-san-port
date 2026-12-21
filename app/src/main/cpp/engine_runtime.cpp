#include "engine_runtime.h"

#include <atomic>
#include <cmath>
#include <mutex>
#include "engine_clock.h"
#include "android_input_adapter.h"
#include "android_game_lifecycle.h"

extern "C" bool gtasan_android_install_upstream_lifecycle() __attribute__((weak));

namespace gtasan::engine_runtime {
namespace {
std::atomic<State> g_state{State::kNotLinked};
std::atomic<int> g_width{0}, g_height{0};
std::atomic<unsigned long long> g_frames{0}, g_ticks{0};
std::atomic<float> g_move_x{0.0f}, g_move_y{0.0f};
std::atomic<bool> g_gamepad_active{false};
std::atomic<float> g_look_x{0.0f}, g_look_y{0.0f};
std::atomic<unsigned int> g_buttons{0};
std::atomic<unsigned long long> g_input_sequence{0};
android_input_adapter::Frame g_game_input{};
std::mutex g_game_input_mutex;
}

void on_host_ready() {
    engine_clock::reset();
    engine_input::reset();
    g_width.store(0);
    g_height.store(0);
    g_frames.store(0);
    g_ticks.store(0);
    g_move_x.store(0.0f);
    g_move_y.store(0.0f);
    g_gamepad_active.store(false);
    g_look_x.store(0.0f);
    g_look_y.store(0.0f);
    g_buttons.store(0);
    g_input_sequence.store(0);
    { std::lock_guard<std::mutex> lock(g_game_input_mutex); g_game_input = {}; }
    g_state.store(State::kHostReady);
}

void on_surface_ready(int width, int height, void* native_display) {
    if (width <= 0 || height <= 0 || g_state.load() == State::kStopped ||
        g_state.load() == State::kNotLinked) {
        on_surface_lost();
        return;
    }
    g_width.store(width);
    g_height.store(height);
    g_state.store(State::kSurfaceReady);
    if (gtasan_android_install_upstream_lifecycle != nullptr)
        gtasan_android_install_upstream_lifecycle();
    android_game_lifecycle::start(width, height, native_display);
}

void on_surface_lost() {
    android_game_lifecycle::surface_lost();
    g_width.store(0);
    g_height.store(0);
    engine_input::reset();
    {
        std::lock_guard<std::mutex> lock(g_game_input_mutex);
        g_game_input = {};
    }
    if (g_state.load() != State::kStopped && g_state.load() != State::kNotLinked)
        g_state.store(State::kHostReady);
}

void on_frame(float delta_seconds) {
    if (g_state.load() != State::kSurfaceReady ||
        !std::isfinite(delta_seconds) || delta_seconds <= 0.0f) return;

    // The concrete upstream adapter owns simulation and rendering once its
    // Android platform replacements are linked and its hooks are installed.
    const auto step = engine_clock::advance(delta_seconds);
    const auto input = engine_input::read();
    { std::lock_guard<std::mutex> lock(g_game_input_mutex); g_game_input = android_input_adapter::read(); }
    g_move_x.store(input.move_x);
    g_move_y.store(input.move_y);
    g_gamepad_active.store(input.gamepad_active);
    g_look_x.store(input.look_x);
    g_look_y.store(input.look_y);
    g_buttons.store(input.buttons);
    g_input_sequence.store(input.sequence);
    g_ticks.fetch_add(static_cast<unsigned long long>(step.ticks));
    android_game_lifecycle::frame();
    g_frames.fetch_add(1);
}

void shutdown() {
    android_game_lifecycle::shutdown();
    engine_clock::reset();
    engine_input::reset();
    g_width.store(0);
    g_height.store(0);
    {
        std::lock_guard<std::mutex> lock(g_game_input_mutex);
        g_game_input = {};
    }
    g_state.store(State::kStopped);
}

android_input_adapter::Frame latest_game_input() {
    std::lock_guard<std::mutex> lock(g_game_input_mutex);
    return g_game_input;
}

engine_input::Snapshot latest_input() {
    return {g_move_x.load(), g_move_y.load(), g_gamepad_active.load(),
            g_look_x.load(), g_look_y.load(), g_buttons.load(), g_input_sequence.load()};
}

State state() { return g_state.load(); }

Diagnostics diagnostics() {
    return {state(), g_width.load(), g_height.load(), g_frames.load(), g_ticks.load()};
}

const char* state_name() {
    switch (state()) {
        case State::kNotLinked: return "not-linked";
        case State::kHostReady: return "host-ready";
        case State::kSurfaceReady: return "surface-ready";
        case State::kStopped: return "stopped";
    }
    return "unknown";
}
}  // namespace gtasan::engine_runtime
