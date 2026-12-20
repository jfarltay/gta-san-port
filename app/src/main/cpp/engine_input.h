#pragma once
namespace gtasan::engine_input {
struct Snapshot { float move_x; float move_y; unsigned int buttons; unsigned long long sequence; };
void update(float x, float y, int buttons);
Snapshot read();
void reset();
}
