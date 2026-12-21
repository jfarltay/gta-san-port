#pragma once
#include "engine_input.h"
#include "android_input_adapter.h"

namespace gtasan::engine_runtime {

// Android host lifecycle boundary. kNotLinked remains explicit until the
// pinned upstream game core and Android platform/plugin adapters are linked.
enum class State { kNotLinked, kHostReady, kSurfaceReady, kStopped };

struct Diagnostics {
    State state;
    int surface_width;
    int surface_height;
    unsigned long long rendered_frames;
    unsigned long long simulation_ticks;
};

void on_host_ready();
void on_surface_ready(int width, int height, void* native_display);
void on_surface_lost();
void on_frame(float delta_seconds);
void shutdown();
State state();
const char* state_name();
Diagnostics diagnostics();
engine_input::Snapshot latest_input();
android_input_adapter::Frame latest_game_input();

}  // namespace gtasan::engine_runtime
