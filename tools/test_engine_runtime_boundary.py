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

print("Android engine-runtime lifecycle contract: PASS")
