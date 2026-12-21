#!/usr/bin/env python3
"""Static contract checks for the Android engine-runtime lifecycle seam."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CPP = ROOT / "app/src/main/cpp"

header = (CPP / "engine_runtime.h").read_text(encoding="utf-8")
runtime = (CPP / "engine_runtime.cpp").read_text(encoding="utf-8")
worker = (CPP / "android_render_worker.cpp").read_text(encoding="utf-8")
cmake = (CPP / "CMakeLists.txt").read_text(encoding="utf-8")
host = (CPP / "android_host.cpp").read_text(encoding="utf-8")
jni = (CPP / "native_bridge.cpp").read_text(encoding="utf-8")
native_engine = (ROOT / "app/src/main/java/com/matrix/gtasan/NativeEngine.kt").read_text(encoding="utf-8")
render_activity = (ROOT / "app/src/main/java/com/matrix/gtasan/GameRenderActivity.kt").read_text(encoding="utf-8")
link_anchor = (CPP / "upstream_engine_link.cpp").read_text(encoding="utf-8")

required_api = (
    "on_host_ready", "on_surface_ready", "on_surface_lost",
    "on_frame", "shutdown", "state_name",
)
for name in required_api:
    assert name in header, f"runtime API missing: {name}"
    assert name in runtime, f"runtime implementation missing: {name}"

for state in ("kNotLinked", "kHostReady", "kSurfaceReady", "kStopped"):
    assert state in runtime, f"runtime state missing: {state}"

for call in ("on_host_ready()", "on_surface_ready(", "on_surface_lost()",
             "on_frame(delta_seconds)", "shutdown()"):
    assert call in worker, f"render worker is not wired to {call}"

assert "engine_runtime.cpp" in cmake, "runtime adapter is not compiled"
# Keep the Android host status explicit: this host exists, but GTA's game
# runtime is not linked yet. Do not couple the test to an old log label.
assert "host=%s" in host and "engine_runtime::state_name()" in host
assert "game-runtime=not-linked" in host
assert "not-linked" in runtime, "unlinked engine state must remain explicit"

# The pinned upstream game/render objects must be linked into the actual JNI
# shared library, and its frame entry points must be forced into the link.
assert "add_library(gtasan_upstream_engine STATIC" in (CPP / "CMakeLists.txt").read_text(encoding="utf-8")
assert "$<TARGET_OBJECTS:gtasan_upstream_game_core>" in (CPP / "CMakeLists.txt").read_text(encoding="utf-8")
assert "$<TARGET_OBJECTS:gtasan_upstream_renderware_core>" in (CPP / "CMakeLists.txt").read_text(encoding="utf-8")
assert "target_link_libraries(gtasan_native PRIVATE gtasan_upstream_engine)" in (CPP / "CMakeLists.txt").read_text(encoding="utf-8")
assert "-Wl,--no-undefined" in (CPP / "CMakeLists.txt").read_text(encoding="utf-8")
assert "&CGame::Process" in link_anchor and "&RenderScene" in link_anchor
assert "gtasan_upstream_engine_symbols_resolved()" in jni

# The Android controls must be observable at the native frame boundary, and
# transient surface loss must clear the previous frame to avoid stuck input.
assert "latest_game_input()" in jni, "JNI input snapshot must read the consumed frame"
assert "getGameInputSnapshot" in jni and "getGameInputSnapshot" in native_engine
assert "NewFloatArray(11)" in jni, "JNI snapshot layout must remain 11 values"
assert "getGameInputSnapshot()" in render_activity, "render diagnostics must consume JNI snapshot"
surface_lost = runtime.split("void on_surface_lost()", 1)[1].split("\n}", 1)[0]
assert "engine_input::reset()" in surface_lost
assert "g_game_input = {}" in surface_lost

print("Android engine-runtime lifecycle contract: PASS")
