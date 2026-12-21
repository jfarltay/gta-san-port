#!/usr/bin/env python3
"""Checks the concrete Android adapter against sa_modern's real lifecycle."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CPP = ROOT / "app/src/main/cpp"
cmake = (CPP / "CMakeLists.txt").read_text(encoding="utf-8")
adapter = (CPP / "android_upstream_lifecycle_adapter.cpp").read_text(encoding="utf-8")
header = (CPP / "android_game_lifecycle.h").read_text(encoding="utf-8")
bridge = (CPP / "android_game_lifecycle.cpp").read_text(encoding="utf-8")
runtime = (CPP / "engine_runtime.cpp").read_text(encoding="utf-8")
worker = (CPP / "android_render_worker.cpp").read_text(encoding="utf-8")

for symbol in (
    "RsEventHandler(rsINITIALIZE", "RsEventHandler(rsRWINITIALIZE",
    "CGame::ShutdownRenderWare()", "RsRwTerminate()", "CGame::FinalShutdown()",
    "CTimer::Initialise()", 'CGame::Initialise("DATA\\\\GTA.DAT")',
    "Idle(reinterpret_cast<void*>",
):
    assert symbol in adapter, f"missing upstream lifecycle call: {symbol}"

for hook in (
    "initialize_platform", "initialize_renderware", "initialize_game",
    "process_and_render_frame", "shutdown_renderware", "shutdown_game",
):
    assert hook in header and hook in bridge and hook in adapter

assert "android_upstream_lifecycle_adapter.cpp" in cmake
assert "gtasan_android_install_upstream_lifecycle" in adapter
assert "gtasan_android_install_upstream_lifecycle" in runtime
assert "android_game_lifecycle::start(width, height, native_display)" in runtime
assert "g_hooks.initialize_game()" in bridge
assert "g_hooks.process_and_render_frame()" in bridge
assert "engine_runtime::on_surface_ready(surface_width, surface_height, window)" in worker
assert worker.index("engine_runtime::on_frame(delta_seconds)") < worker.index("android_egl::swap(true)")
print("Concrete sa_modern Android lifecycle adapter: PASS")
