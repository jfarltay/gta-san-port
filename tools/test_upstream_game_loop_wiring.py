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
require("android_upstream_game::initialize(probe, width, height)" in WORKER, "worker must initialize Game Core with the active Android window")
require("android_egl::create(window)" in GAME, "Game Core must create EGL from the active Android window before RenderWare")
BRIDGE = (CPP / "android_upstream_bridge.cpp").read_text()
require('#include "gl_loader.h"' in BRIDGE,
        "Android renderer bridge must include the upstream GLAD loader")
require("PortLoadGL(gtasan::android_egl::get_proc_address, false)" in BRIDGE,
        "Android must load GLES entry points from the current EGL context")
require("GLAD_GL_ES_VERSION_3_0" in BRIDGE and "gtasa_gl.BlitFramebuffer" in BRIDGE,
        "Android must reject a loader result that lacks the GLES3 framebuffer blit entry point")
require("glGetString(GL_VERSION)" in BRIDGE,
        "Android must record the actual current GL implementation before RenderWare startup")
require(BRIDGE.index("gtasan::android_egl::create(window)") <
        BRIDGE.index("PortLoadGL(gtasan::android_egl::get_proc_address, false)"),
        "GLES entry points must load only after EGL context creation")
EGL = (CPP / "android_egl.cpp").read_text()
require("EGL ES3 context reused for upstream platform request" in EGL,
        "upstream platform GL-context request must reuse the Android-created EGL context")
require("native_window == window" in EGL,
        "EGL context reuse must be restricted to the same native window")
require("EGL_OPENGL_ES3_BIT_KHR" in EGL,
        "EGL configs must advertise GLES3 for the upstream RenderWare back-buffer blit path")
require("EGL_CONTEXT_CLIENT_VERSION, 3" in EGL,
        "EGL must request a GLES3 context required by the RenderWare blit path")
require("client_version < 3" in EGL,
        "Android must reject an ES2 context because the upstream renderer requires glBlitFramebuffer")
require("EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR" in EGL,
        "EGL must select a config capable of creating an ES3 context")
require("rgba_depth24_es2" not in EGL and "rgba_depth16_es2" not in EGL,
        "ES2-only EGL configs must not be accepted by the renderer")
BRIDGE = (CPP / "android_upstream_bridge.cpp").read_text()
require("RenderWare context handoff failed" in BRIDGE,
        "RenderWare EGL context handoff failures must be logged")
require("RenderWare frame presentation failed" in BRIDGE,
        "RenderWare EGL swap failures must be logged")
require("ANativeWindow_release(probe)" in WORKER, "worker must release acquired Android window references")
require("acquire_surface(&generation)" in WORKER, "surface window and generation must be acquired atomically")
require("ANativeWindow_release(probe);\n            android_upstream_game::shutdown();" not in WORKER,
        "surface replacement must not release the new window before Game Core initialization")
HOST = (CPP / "android_host.cpp").read_text()
PAUSE = HOST[HOST.index("void on_pause()"):HOST.index("void set_gl_context_ready")]
require("release_window_locked()" not in PAUSE,
        "Activity pause must preserve a still-valid SurfaceView native window for resume")
require("surface_revision.fetch_add(1)" not in PAUSE,
        "Activity pause must not invalidate a SurfaceView generation without surface destruction")
require("android_upstream_game::frame()" in WORKER, "worker must execute upstream frames")
require("android_upstream_game::shutdown()" in WORKER, "worker must shut down Game Core")

# These are the pinned sa_modern event and gameplay entry points. rsIDLE with
# a non-null parameter reaches Idle's simulation and 3D render path.
for symbol in (
    "RsEventHandler(rsINITIALIZE, nullptr)",
    "RsEventHandler(rsRWINITIALIZE, nullptr)",
    "CGame::InitialiseEssentialsAfterRW()",
    "CGame::InitialiseCoreDataAfterRW()",
    "RsEventHandler(rsIDLE, reinterpret_cast<void*>(1))",
):
    require(symbol in GAME, "missing real sa_modern startup/frame call: " + symbol)

# Match the pinned upstream startup order. In particular, the core-data
# function's bool return is not a success flag (the upstream Linux entry point
# deliberately ignores it), and the first visible state is the frontend.
require(GAME.index("CLoadingScreen::Init(true)") < GAME.index("CGame::InitialiseEssentialsAfterRW()"),
        "loading screen must initialize before game essentials")
require(GAME.index("CGame::InitialiseEssentialsAfterRW()") < GAME.index("CGame::InitialiseCoreDataAfterRW()"),
        "game essentials must initialize before core data")
require("if (!CGame::InitialiseCoreDataAfterRW())" not in GAME,
        "core-data return value must not be treated as a fatal startup result")
require("gGameState = GS_INIT_FRONTEND;" in GAME, "startup must enter the upstream frontend state")
require("RsEventHandler(rsFRONTENDIDLE, nullptr)" in GAME, "frontend must render through rsFRONTENDIDLE")
require("CLoadingScreen::DoPCTitleFadeOut()" in GAME, "frontend transition must fade out the loading screen")
PLATFORM = (CPP / "android_upstream_platform.cpp").read_text()
require("FrontEndMenuManager.LoadSettings()" in PLATFORM, "Android platform must load frontend settings")
for stage in ("Initializing sa_modern platform", "Creating RenderWare and GLES3 renderer",
              "Initializing core game data", "GTA frontend initialized; rendering main menu"):
    require(stage in GAME, "missing startup diagnostic stage: " + stage)

# Ensure the native shared library receives both upstream object groups.
require("$<TARGET_OBJECTS:gtasan_upstream_game_core>" in CMAKE, "Game Core objects are not linked")
require("$<TARGET_OBJECTS:gtasan_upstream_renderware_core>" in CMAKE, "RenderWare objects are not linked")
require("$<TARGET_OBJECTS:gtasan_upstream_es2_renderer>" in CMAKE, "GLES2 renderer objects are not linked")
require('thirdparty/glad/src/gl.c' in CMAKE, "pinned GLAD implementation is not compiled into gtasan_native")
require('GTASAN_GLAD_SOURCE' in CMAKE and 'if(NOT EXISTS "${GTASAN_GLAD_SOURCE}")' in CMAKE,
        "CMake must fail early when the pinned GLAD implementation is missing")

print("PASS: Android SurfaceView -> native render worker -> sa_modern Game Core -> RenderWare/GLES2 frame loop")
