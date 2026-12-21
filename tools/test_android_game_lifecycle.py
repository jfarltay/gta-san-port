#!/usr/bin/env python3
"""Static contract checks for the Android-to-upstream GTA lifecycle bridge."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CPP = ROOT / "app/src/main/cpp"
cmake = (CPP / "CMakeLists.txt").read_text(encoding="utf-8")
bridge_h = (CPP / "android_game_lifecycle.h").read_text(encoding="utf-8")
bridge_cpp = (CPP / "android_game_lifecycle.cpp").read_text(encoding="utf-8")
runtime = (CPP / "engine_runtime.cpp").read_text(encoding="utf-8")
worker = (CPP / "android_render_worker.cpp").read_text(encoding="utf-8")
host = (CPP / "android_host.cpp").read_text(encoding="utf-8")

for callback in (
    "initialize_before_renderware", "initialize_rw_engine", "attach_plugins", "initialize_renderware",
    "initialize_game", "process_game", "render_scene",
    "shutdown_renderware", "shutdown_rw_engine", "final_shutdown",
):
    assert callback in bridge_h, f"missing lifecycle callback: {callback}"
    assert callback in bridge_cpp, f"callback is not consumed: {callback}"

assert '"DATA\\\\GTA.DAT"' in bridge_cpp
assert "android_game_lifecycle.cpp" in cmake
assert "android_game_lifecycle::start(" in runtime
assert "android_game_lifecycle::frame()" in runtime
assert "android_game_lifecycle::surface_lost()" in runtime
assert "android_game_lifecycle::shutdown()" in runtime
assert "game-runtime=%s" in host
assert "android_game_lifecycle::state_name()" in host
assert "engine_runtime::on_frame(delta_seconds)" in worker

# The original entry points are intentionally not called until the Android
# RenderWare/platform hooks are installed; never report a fake running game.
assert "kWaitingForPlatform" in bridge_cpp
assert "g_state = State::kRunning" in bridge_cpp
assert "if (!g_hooks_installed)" in bridge_cpp
print("Android upstream game lifecycle bridge: PASS")
