#pragma once
namespace gtasan::engine_input {
struct Snapshot {
    float move_x;
    float move_y;
    float look_x;
    float look_y;
    unsigned int buttons;
    unsigned long long sequence;
};
void update(float x, float y, int buttons);
void update_motion(float yaw_rate, float pitch_rate);
Snapshot read();
void reset();
}
