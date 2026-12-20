#include "engine_runtime.h"

#include <atomic>
#include <cmath>
#include "engine_clock.h"
#include "engine_input.h"

namespace gtasan::engine_runtime {
namespace {
std::atomic<State> g_state{State::kNotLinked};
std::atomic<int> g_width{0};
std::atomic<int> g_height{0};
std::atomic<unsigned long long> g_frames{0};
std::atomic<float> g_move_x{0.0f}, g_move_y{0.0f};
std::atomic<float> g_look_x{0.0f}, g_look_y{0.0f};
std::atomic<unsigned int> g_buttons{0};
std::atomic<unsigned long long> g_input_sequence{0};
}

void on_host_ready() {
    engine_clock::reset();
    engine_input::reset();
    g_frames.store(0);
    g_state.store(State::kHostReady);
}

void on_surface_ready(int width, int height) {
    if (width <= 0 || height <= 0) {
        on_surface_lost();
        return;
    }
    g_width.store(width);
    g_height.store(height);
    g_state.store(State::kSurfaceReady);
}

void on_surface_lost() {
    g_width.store(0);
    g_height.store(0);
    g_state.store(State::kHostReady);
}

void on_frame(float delta_seconds) {
    if (g_state.load() != State::kSurfaceReady ||
        !std::isfinite(delta_seconds) || delta_seconds <= 0.0f) {
        return;
    }
    // Frame accounting is intentionally separate from gameplay simulation.
    // The upstream game tick will replace this once its platform layer is ported.
    const auto step = engine_clock::advance(delta_seconds);
    const auto input = engine_input::read();
    g_move_x.store(input.move_x);
    g_move_y.store(input.move_y);
    g_look_x.store(input.look_x);
    g_look_y.store(input.look_y);
    g_buttons.store(input.buttons);
    g_input_sequence.store(input.sequence);
    g_frames.fetch_add(static_cast<unsigned long long>(step.ticks));
}

void shutdown() {
    engine_clock::reset();
    engine_input::reset();
    g_width.store(0);
    g_height.store(0);
    g_state.store(State::kStopped);
}

engine_input::Snapshot latest_input() {
    return {g_move_x.load(), g_move_y.load(), g_look_x.load(), g_look_y.load(),
            g_buttons.load(), g_input_sequence.load()};
}

State state() {
    return g_state.load();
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
