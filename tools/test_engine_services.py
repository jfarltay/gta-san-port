#!/usr/bin/env python3
"""Host-side tests for Android engine services (no Android SDK required)."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
cpp = root / "app/src/main/cpp"
source = r'''
#include "engine_input.h"
#include "engine_clock.h"
#include "engine_graphics_config.h"
#include "game_data_mount.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
int main(int argc, char** argv) {
    using namespace gtasan;
    engine_input::update(2.0f, -2.0f, -1);
    auto input = engine_input::read();
    assert(input.move_x == 1.0f && input.move_y == -1.0f);
    assert(input.buttons == 0x7fffffffU && input.sequence == 1);
    engine_input::update(std::numeric_limits<float>::quiet_NaN(), 0.25f, 3);
    input = engine_input::read();
    assert(input.move_x == 0.0f && input.move_y == 0.25f && input.buttons == 3);
    engine_input::reset();
    assert(engine_input::read().buttons == 0);

    auto config = engine_graphics_config::sanitize({9000, -2, 999, 9.0f, true, true});
    assert(config.width == 3840 && config.height == 0 && config.fps_cap == 120);
    assert(config.render_scale == 1.0f);
    engine_graphics_config::set({1280,720,45,0.75f,true,false});
    config = engine_graphics_config::get();
    assert(config.width == 1280 && config.height == 720 && config.fps_cap == 45);
    assert(config.render_scale == 0.75f && config.shadows && !config.reflections);

    engine_clock::reset();
    auto step = engine_clock::advance(1.0f);
    assert(step.delta_seconds <= 0.25f && step.ticks <= 8);
    assert(step.interpolation >= 0.0f && step.interpolation < 1.0f);
    engine_clock::reset();
    step = engine_clock::advance(std::numeric_limits<float>::quiet_NaN());
    assert(step.ticks == 0 && step.delta_seconds == 0.0f);

    assert(argc == 2);
    assert(game_data_mount::mount(argv[1]));
    assert(game_data_mount::is_mounted());
    assert(game_data_mount::status()[0] == 'm');
    game_data_mount::unmount();
    assert(!game_data_mount::is_mounted());
    assert(!game_data_mount::mount(std::string(argv[1]) + "/missing"));
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="gtasan-engine-test-") as tmp:
    temp = Path(tmp)
    harness = temp / "test.cpp"
    binary = temp / "test"
    data = temp / "game-data"
    data.mkdir()
    harness.write_text(source, encoding="utf-8")
    command = [
        "g++", "-std=c++17", "-pthread", "-I", str(cpp), str(harness),
        str(cpp / "engine_input.cpp"), str(cpp / "engine_clock.cpp"),
        str(cpp / "engine_graphics_config.cpp"), str(cpp / "game_data_mount.cpp"),
        "-o", str(binary),
    ]
    subprocess.run(command, check=True)
    subprocess.run([str(binary), str(data)], check=True)
print("Engine services native tests: PASS")
