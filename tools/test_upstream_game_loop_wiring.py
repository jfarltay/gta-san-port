#!/usr/bin/env python3
"""Guard the Android entry point to the pinned sa_modern game loop."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CPP = ROOT / "app/src/main/cpp"
ACTIVITY = (ROOT / "app/src/main/java/com/matrix/gtasan/GameRenderActivity.kt").read_text()
WORKER = (CPP / "android_render_worker.cpp").read_text()
GAME = (CPP / "android_upstream_game.cpp").read_text()
CMAKE = (CPP / "CMakeLists.txt").read_text()

def require(condition, message):
    if not condition:
        raise SystemExit("FAIL: " + message)

# The Play activity must provide a native SurfaceView surface, not the old
# Kotlin diagnostic GL scene, to the dedicated native render thread.
require("SurfaceView(this)" in ACTIVITY, "GameRenderActivity must host an Android SurfaceView")
require("NativeEngine.setSurface(holder.surface)" in ACTIVITY, "Surface creation/change must reach the native host")
require("NativeEngine.setSurface(null)" in ACTIVITY, "Surface destruction must be forwarded")
require("NativeEngine.onAppResume()" in ACTIVITY, "resume must start the native render worker")
require("LosSantosGLView" not in ACTIVITY, "the diagnostic GL scene must not be the gameplay entry point")
require("GAME ENGINE NOT LINKED" not in ACTIVITY, "stale not-linked UI label remains")

# The worker owns the render thread and drives the real upstream lifecycle.
require('#include "android_upstream_game.h"' in WORKER, "render worker must include upstream game bridge")
require("android_upstream_game::initialize(width, height)" in WORKER, "worker must initialize Game Core")
require("android_upstream_game::frame()" in WORKER, "worker must execute upstream frames")
require("android_upstream_game::shutdown()" in WORKER, "worker must shut down Game Core")

# These are the pinned sa_modern event and gameplay entry points. rsIDLE with
# a non-null parameter reaches Idle's simulation and 3D render path.
for symbol in (
    "RsEventHandler(rsINITIALIZE, nullptr)",
    "RsEventHandler(rsRWINITIALIZE, nullptr)",
    "CGame::InitialiseEssentialsAfterRW()",
    "CGame::InitialiseCoreDataAfterRW()",
    "InitialiseGame();",
    "RsEventHandler(rsIDLE, reinterpret_cast<void*>(1))",
):
    require(symbol in GAME, "missing real sa_modern startup/frame call: " + symbol)

# Core data must be ready before the upstream loading screen draws, and every
# initialization failure must stop startup instead of entering the game loop.
require("if (!CGame::InitialiseCoreDataAfterRW())" in GAME, "core-data initialization failure must be handled")
require(GAME.index("CGame::InitialiseEssentialsAfterRW()") < GAME.index("CGame::InitialiseCoreDataAfterRW()"),
        "game essentials must initialize before core data")
require(GAME.index("CGame::InitialiseCoreDataAfterRW()") < GAME.index("CLoadingScreen::Init(true)"),
        "loading screen must start after core game services")
require(GAME.index("CLoadingScreen::Init(true)") < GAME.index("InitialiseGame();"),
        "loading screen must be prepared before loading the game world")
for stage in ("Initializing sa_modern platform", "Creating RenderWare and GLES2 renderer",
              "Initializing core game data", "Loading DATA/GTA.DAT and initializing the game world"):
    require(stage in GAME, "missing startup diagnostic stage: " + stage)

# Ensure the native shared library receives both upstream object groups.
require("$<TARGET_OBJECTS:gtasan_upstream_game_core>" in CMAKE, "Game Core objects are not linked")
require("$<TARGET_OBJECTS:gtasan_upstream_renderware_core>" in CMAKE, "RenderWare objects are not linked")
require("$<TARGET_OBJECTS:gtasan_upstream_es2_renderer>" in CMAKE, "GLES2 renderer objects are not linked")

print("PASS: Android SurfaceView -> native render worker -> sa_modern Game Core -> RenderWare/GLES2 frame loop")
