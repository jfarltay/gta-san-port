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
#include <vector>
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
    const std::filesystem::path selected(argv[1]);
    const auto game = selected / "Nested" / "Grand Theft Auto San Andreas";
    std::filesystem::create_directories(game / "data");
    std::filesystem::create_directories(game / "models" / "coll");
    std::filesystem::create_directories(game / "audio");
    std::ofstream(game / "gta_sa.exe").put('x');
    std::ofstream(game / "data" / "gta.dat").put('x');
    std::ofstream(game / "models" / "gta3.img").put('x');
    {
        static constexpr char version[] = "grandtheftauto3";
        std::vector<char> bytes(100 + (sizeof(version) - 2) * 100 + 1, 0);
        for (std::size_t i = 0; i < sizeof(version) - 1; ++i)
            bytes[100 + i * 100] = static_cast<char>(static_cast<unsigned char>(version[i]) + 23u);
        std::ofstream peds(game / "models" / "coll" / "peds.col", std::ios::binary);
        peds.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }

    std::string error;
    assert(game_data_mount::validate(selected.string(), &error));
    assert(error.empty());
    assert(game_data_mount::mount(selected.string()));
    assert(game_data_mount::is_mounted());
    assert(std::filesystem::equivalent(game_data_mount::root(), game));
    assert(std::string(game_data_mount::status()) == "validated-and-mounted");
    game_data_mount::unmount();
    assert(!game_data_mount::is_mounted());
    assert(!game_data_mount::mount((selected / "missing").string()));
    assert(!game_data_mount::validate(selected.string() + "/missing", &error));
    assert(!error.empty());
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
