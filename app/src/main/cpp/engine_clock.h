#pragma once
namespace gtasan::engine_clock {
struct Step { float delta_seconds; float interpolation; int ticks; };
void reset();
Step advance(float elapsed_seconds);
}
