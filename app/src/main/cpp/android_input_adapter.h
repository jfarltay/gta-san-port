#pragma once
#include "engine_input.h"

namespace gtasan::android_input_adapter {
// Stable Android key codes used by android.view.KeyEvent for WASD.
constexpr int kKeyA = 29;
constexpr int kKeyD = 32;
constexpr int kKeyS = 47;
constexpr int kKeyW = 51;

// Bit layout emitted by GameRenderActivity: touch jump/action/run are bits 0-2;
// keyboard/gamepad buttons retain the additional bits defined in that activity.
struct Frame {
    float move_x;
    float move_y;
    float look_x;
    float look_y;
    unsigned int raw_buttons;
    bool jump;
    bool action;
    bool run;
    bool sprint;
    bool fire;
    bool aim;
    unsigned long long sequence;
};

Frame read();
}
