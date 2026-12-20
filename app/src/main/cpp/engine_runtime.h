#pragma once
#include "engine_input.h"

namespace gtasan::engine_runtime {

// Android-facing lifecycle boundary for the future sa_modern game runtime.
// This adapter deliberately does not claim that the upstream engine is linked.
enum class State {
    kNotLinked,
    kHostReady,
    kSurfaceReady,
    kStopped
};

void on_host_ready();
void on_surface_ready(int width, int height);
void on_surface_lost();
void on_frame(float delta_seconds);
void shutdown();
State state();
const char* state_name();
engine_input::Snapshot latest_input();

}  // namespace gtasan::engine_runtime
