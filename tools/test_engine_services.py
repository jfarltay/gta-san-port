#!/usr/bin/env python3
"""Native tests for the Android lifecycle and user-supplied game-data gate."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
cpp = root / "app/src/main/cpp"
source = r'''
#include "engine_input.h"
#include "android_game_files.h"
#include "android_input_adapter.h"
#include "engine_clock.h"
#include "engine_graphics_config.h"
#include "engine_runtime.h"
#include "android_game_lifecycle.h"
#include "game_data_mount.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <unistd.h>
#include <vector>
static std::vector<std::string> lifecycle_calls;
static bool init_before_rw() { lifecycle_calls.push_back("before-rw"); return true; }
static bool init_rw_engine() { lifecycle_calls.push_back("rw-engine"); return true; }
static bool attach_plugins() { lifecycle_calls.push_back("plugins"); return true; }
static bool init_renderware(int width, int height) {
    assert(width == 1280 && height == 720);
    lifecycle_calls.push_back("renderware");
    return true;
}
static bool init_game(const char* data_file) {
    assert(std::string(data_file) == "DATA\\\\GTA.DAT");
    lifecycle_calls.push_back("game");
    return true;
}
static void process_game() { lifecycle_calls.push_back("process"); }
static void render_scene() { lifecycle_calls.push_back("render"); }
static void shutdown_renderware() { lifecycle_calls.push_back("shutdown-renderware"); }
static void shutdown_rw_engine() { lifecycle_calls.push_back("shutdown-rw"); }
static void final_shutdown() { lifecycle_calls.push_back("final-shutdown"); }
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
    engine_input::set_key_state(android_input_adapter::kKeyW, true);
    engine_input::update(0.25f, 0.5f, 7);
    engine_input::update_gamepad_move(-0.6f, 0.4f);
    auto game_input = android_input_adapter::read();
    assert(game_input.move_x == -0.6f && game_input.move_y == 0.4f);
    engine_input::update_gamepad_move(0.0f, 0.0f);
    game_input = android_input_adapter::read();
    assert(game_input.move_x == 0.25f && game_input.move_y == -1.0f);
    assert(game_input.jump && game_input.action && game_input.run);
    engine_input::set_key_state(android_input_adapter::kKeyW, false);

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
    engine_clock::reset();
    step = engine_clock::advance(std::numeric_limits<float>::quiet_NaN());
    assert(step.ticks == 0 && step.delta_seconds == 0.0f);

    engine_runtime::on_host_ready();
    assert(engine_runtime::state() == engine_runtime::State::kHostReady);
    engine_runtime::on_surface_ready(1280, 720);
    assert(engine_runtime::state() == engine_runtime::State::kSurfaceReady);
    engine_input::update(0.25f, 0.5f, 3);
    engine_input::update_gamepad_move(0.0f, 0.0f);
    engine_input::set_key_state(android_input_adapter::kKeyW, true);
    engine_runtime::on_frame(1.0f / 30.0f);
    const auto frame_input = engine_runtime::latest_game_input();
    assert(frame_input.move_x == 0.25f && frame_input.move_y == -1.0f);
    assert(frame_input.jump && frame_input.action);
    auto diag = engine_runtime::diagnostics();
    assert(diag.surface_width == 1280 && diag.surface_height == 720);
    assert(diag.rendered_frames == 1 && diag.simulation_ticks == 1);
    engine_input::set_key_state(android_input_adapter::kKeyW, false);
    engine_runtime::on_surface_lost();
    assert(engine_runtime::state() == engine_runtime::State::kHostReady);
    engine_runtime::on_frame(1.0f / 30.0f);
    assert(engine_runtime::diagnostics().rendered_frames == 1);
    engine_runtime::shutdown();
    assert(engine_runtime::state() == engine_runtime::State::kStopped);

    android_game_lifecycle::Hooks hooks{
        init_before_rw, init_rw_engine, attach_plugins, init_renderware,
        init_game, process_game, render_scene, shutdown_renderware,
        shutdown_rw_engine, final_shutdown
    };
    assert(android_game_lifecycle::install_hooks(hooks));
    assert(android_game_lifecycle::start(1280, 720));
    android_game_lifecycle::frame();
    android_game_lifecycle::surface_lost();
    assert(android_game_lifecycle::start(1280, 720));
    android_game_lifecycle::shutdown();
    const std::vector<std::string> expected_lifecycle{
        "before-rw", "rw-engine", "plugins", "renderware", "game",
        "process", "render", "shutdown-renderware", "renderware",
        "shutdown-renderware", "shutdown-rw", "final-shutdown"
    };
    assert(lifecycle_calls == expected_lifecycle);

    assert(argc == 2);
    const std::filesystem::path base(argv[1]);
    std::filesystem::create_directories(base / "data");
    std::filesystem::create_directories(base / "models");
    assert(game_data_mount::mount(argv[1]));
    std::vector<std::string> missing;
    assert(!game_data_mount::validate_required_layout(&missing));
    assert(missing.size() == 2);
    std::ofstream(base / "data/gta.dat") << "test";
    std::ofstream(base / "models/gta3.img") << "test";
    assert(android_game_files::exists("data/gta.dat"));
    assert(android_game_files::size("data/gta.dat") == 4);
    assert(!android_game_files::exists("../outside"));
    assert(!android_game_files::exists("/etc/passwd"));
    assert(!android_game_files::exists("data/../../etc/passwd"));
    assert(android_game_files::open_read("data") == -1);
    const auto outside = base.parent_path() / "outside-game-file";
    std::ofstream(outside) << "outside";
    std::filesystem::create_symlink(outside, base / "outside-link");
    assert(!android_game_files::exists("outside-link"));
    const int fd = android_game_files::open_read("data/gta.dat");
    assert(fd >= 0);
    close(fd);
    std::vector<std::string> entries;
    assert(android_game_files::list_directory("data", &entries));
    assert(entries.size() == 1 && entries[0] == "gta.dat");
    assert(game_data_mount::validate_required_layout(&missing));
    assert(missing.empty());
    game_data_mount::unmount();
    assert(!game_data_mount::is_mounted());
    assert(!game_data_mount::validate_required_layout(&missing));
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
        str(cpp / "engine_graphics_config.cpp"), str(cpp / "android_game_lifecycle.cpp"),
        str(cpp / "engine_runtime.cpp"),
        str(cpp / "game_data_mount.cpp"), str(cpp / "android_game_files.cpp"),
        str(cpp / "android_input_adapter.cpp"), "-o", str(binary),
    ]
    subprocess.run(command, check=True)
    subprocess.run([str(binary), str(data)], check=True)
print("Android runtime lifecycle and game-data layout tests: PASS")
