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
assert "game-runtime=%s" in host
assert "android_game_lifecycle::state_name()" in host
assert "android_game_lifecycle::frame()" in runtime
assert "android_game_lifecycle::start(width, height, native_display)" in runtime
assert "android_game_lifecycle::surface_lost()" in runtime
assert "android_game_lifecycle::shutdown()" in runtime
assert "not-linked" in runtime, "unlinked engine state must remain explicit"

# Compile the pinned upstream source slice as object targets only.
# Do not create or link a static archive: extracting Linux renderer objects
# would pull unresolved SDL/window and PC RenderWare pipeline symbols.
assert "add_custom_target(gtasan_upstream_engine)" in cmake
assert "add_dependencies(gtasan_upstream_engine" in cmake
assert "gtasan_upstream_game_core" in cmake
assert "gtasan_upstream_renderware_core" in cmake
assert "add_library(gtasan_upstream_engine STATIC" not in cmake
assert "target_link_libraries(gtasan_native PRIVATE gtasan_upstream_engine)" not in cmake
assert "list(FILTER GTASAN_NATIVE_LINK_LIBRARIES EXCLUDE REGEX \"gtasan_upstream_engine\")" not in cmake
assert "$<TARGET_OBJECTS:gtasan_upstream_game_core>" in cmake
assert "$<TARGET_OBJECTS:gtasan_upstream_renderware_core>" in cmake
assert "target_sources(gtasan_native PRIVATE upstream_engine_link.cpp)" not in cmake
assert "-Wl,--no-undefined" in cmake
assert "game-runtime=%s" in host
assert "android_game_lifecycle::state_name()" in host
assert "gtasan_upstream_engine_symbols_resolved" not in jni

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
