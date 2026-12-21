#pragma once
namespace gtasan::engine_input {
struct Snapshot {
    float move_x;
    float move_y;
    bool gamepad_active;
    float look_x;
    float look_y;
    unsigned int buttons;
    unsigned long long sequence;
};
void update(float x, float y, int buttons);
void update_gamepad_move(float x, float y);
void update_motion(float yaw_rate, float pitch_rate);
void set_key_state(int key_code, bool pressed);
bool key_pressed(int key_code);
Snapshot read();
void reset();
}
