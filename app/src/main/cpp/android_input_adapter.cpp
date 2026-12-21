#include "android_input_adapter.h"
#include <algorithm>

namespace gtasan::android_input_adapter {
namespace {
bool key(int code) { return engine_input::key_pressed(code); }
bool bit(unsigned int mask, unsigned int index) { return (mask & (1u << index)) != 0; }
}
Frame read() {
    const auto input = engine_input::read();
    const float keyboard_x = (key(kKeyD) ? 1.0f : 0.0f) - (key(kKeyA) ? 1.0f : 0.0f);
    const float keyboard_y = (key(kKeyS) ? 1.0f : 0.0f) - (key(kKeyW) ? 1.0f : 0.0f);
    return {
        !input.gamepad_active && keyboard_x != 0.0f ? keyboard_x : input.move_x,
        !input.gamepad_active && keyboard_y != 0.0f ? keyboard_y : input.move_y,
        input.look_x, input.look_y, input.buttons,
        bit(input.buttons, 0), bit(input.buttons, 1), bit(input.buttons, 2),
        bit(input.buttons, 3), bit(input.buttons, 4), bit(input.buttons, 5),
        input.sequence
    };
}
}
