#include "engine_input.h"
#include <atomic>
#include <algorithm>
#include <cmath>
#include <array>
namespace gtasan::engine_input {
namespace {
std::atomic<float> x{0}, y{0}, gamepad_x{0}, gamepad_y{0}, look_x{0}, look_y{0};
std::atomic<unsigned int> mask{0};
std::atomic<unsigned long long> seq{0};
std::array<std::atomic<unsigned char>, 512> keys{};
}
void update(float nx, float ny, int buttons) {
    x.store(std::isfinite(nx) ? std::clamp(nx,-1.0f,1.0f) : 0.0f);
    y.store(std::isfinite(ny) ? std::clamp(ny,-1.0f,1.0f) : 0.0f);
    mask.store(static_cast<unsigned int>(buttons) & 0x7fffffffU);
    seq.fetch_add(1);
}
void update_gamepad_move(float nx, float ny) {
    gamepad_x.store(std::isfinite(nx) ? std::clamp(nx,-1.0f,1.0f) : 0.0f);
    gamepad_y.store(std::isfinite(ny) ? std::clamp(ny,-1.0f,1.0f) : 0.0f);
    seq.fetch_add(1);
}
void update_motion(float yaw_rate, float pitch_rate) {
    look_x.store(std::isfinite(yaw_rate) ? std::clamp(yaw_rate,-8.0f,8.0f) : 0.0f);
    look_y.store(std::isfinite(pitch_rate) ? std::clamp(pitch_rate,-8.0f,8.0f) : 0.0f);
    seq.fetch_add(1);
}
void set_key_state(int key_code, bool pressed) {
    if (key_code < 0 || key_code >= static_cast<int>(keys.size())) return;
    keys[static_cast<std::size_t>(key_code)].store(pressed ? 1 : 0);
    seq.fetch_add(1);
}
bool key_pressed(int key_code) {
    if (key_code < 0 || key_code >= static_cast<int>(keys.size())) return false;
    return keys[static_cast<std::size_t>(key_code)].load() != 0;
}
Snapshot read() {
    const float gx = gamepad_x.load(), gy = gamepad_y.load();
    const bool gamepad_active = std::abs(gx) > 0.12f || std::abs(gy) > 0.12f;
    return {gamepad_active ? gx : x.load(), gamepad_active ? gy : y.load(),
            gamepad_active, look_x.load(), look_y.load(), mask.load(), seq.load()};
}
void reset() {
    update(0,0,0);
    update_gamepad_move(0,0);
    update_motion(0,0);
    for (auto& key : keys) key.store(0);
}
}
