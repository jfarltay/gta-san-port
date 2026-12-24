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
require("#include <dlfcn.h>" in EGL and 'dlopen("libGLESv3.so"' in EGL and "dlsym(gles3, name)" in EGL,
        "GLAD resolver must fall back to Android GLES shared-library symbols when eglGetProcAddress misses core entry points")
require("glViewport(0, 0, drawable_width, drawable_height)" in BRIDGE,
        "Android must initialize the viewport to the actual EGL drawable dimensions")
require("Initial GLES viewport failed" in BRIDGE and "drawable has invalid size" in BRIDGE,
        "invalid EGL drawable and initial viewport failures must be reported before game startup")
require("rgba_depth24_es2" not in EGL and "rgba_depth16_es2" not in EGL,
        "ES2-only EGL configs must not be accepted by the renderer")
require("eglBindAPI(EGL_OPENGL_ES_API)" in EGL,
        "EGL must explicitly bind the OpenGL ES client API before creating the context")
require("eglBindAPI(EGL_OPENGL_ES_API) on render thread" in EGL,
        "EGL must rebind the thread-local GLES API before RenderQueue takes the context")
require("rgba_depth16_stencil8" in EGL and "rgba_no_depth" in EGL,
        "EGL config selection must include practical GLES3 fallbacks for Android GPU drivers")
require("ANativeWindow_setBuffersGeometry" in EGL and "geometry_result != 0" in EGL,
        "native window buffer format negotiation failures must be reported")
require("eglGetCurrentContext() != context" in EGL and "eglGetCurrentSurface(EGL_DRAW)" in EGL,
        "EGL must verify that the expected context and window surface are actually current")
require("eglQuerySurface(display, surface, EGL_WIDTH, &w)" in EGL and "w <= 0 || h <= 0" in EGL,
        "EGL must reject invalid drawable dimensions instead of starting a blank renderer")
require("EGL unbind requested on owner thread" in EGL,
        "EGL context handoff must not silently unbind an unrelated context")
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
require("PCTempJoyState" in GAME and "engine_input::read()" in GAME,
        "Android virtual controls and keyboard state must reach the upstream CPad input path")
require("state.ButtonCross = down(0)" in GAME and "state.LeftStickX" in GAME,
        "Android pad buttons and analog stick must be mapped into GTA controller state")
require('setenv("GTASA_PORT_PLAY", "1", 1)' in GAME,
        "Android first launch must use upstream direct-to-game startup mode")
require('std::getenv("GTASA_PORT_PLAY") && FrontEndMenuManager.m_field5c' in GAME,
        "direct play must clear the frontend pause before starting the game")
require("CTimer::EndUserPause()" in GAME and "android_upstream_restore_frontend_gamma()" in GAME,
        "direct play must restore the game timer and configured gamma to prevent a persistent dark screen")
require("FrontEndMenuManager.m_field5c && !FrontEndMenuManager.WantsToLoad" in GAME,
        "frontend must remain active until it closes or requests a load")
require("gGameState = GS_INIT_PLAYING_GAME" in GAME and "InitialiseGame()" in GAME,
        "frontend exit must invoke the upstream GTA world initialization routine")
require("AudioEngine.StartLoadingTune()" in GAME and "AudioEngine.InitialisePostLoading()" in GAME,
        "world transition must preserve upstream loading-audio lifecycle")
DIAGNOSTICS = (CPP / "android_render_diagnostics.h").read_text()
for counter in ("game_frames", "frontend_frames", "gameplay_frames", "camera_begin_calls",
                "camera_begin_success", "camera_show_calls", "swap_calls", "swap_success", "swap_failures",
                "context_handoff_calls", "context_handoff_success", "context_handoff_failures", "presented_fps"):
    require(counter in DIAGNOSTICS, "missing runtime rendering diagnostic counter: " + counter)
require("swap_success.fetch_add" in BRIDGE and "swap_failures.fetch_add" in BRIDGE,
        "actual EGL presentation successes and failures must be counted")
require("context_handoff_success.fetch_add" in BRIDGE and "context_handoff_failures.fetch_add" in BRIDGE,
        "RenderQueue EGL context handoff results must be counted")
require("| game=%llu front=%llu play=%llu | camera=%llu/%llu raster=%llu | swap=%llu/%llu fail=%llu | PRESENT-FPS=%llu | game-frame=%lluus | EGL-thread=%llu/%llu fail=%llu" in HOST,
        "native status must expose game, real presentation FPS, and EGL thread handoff counters")
require("android_render_diagnostics::presented_fps.store" in WORKER,
        "presented FPS must be measured from successful EGL swaps, not only game-loop iterations")
require("game_frame_time_us.store" in WORKER and "LOOP-FPS=%d" in HOST,
        "the overlay must distinguish loop FPS, presented FPS, and native frame execution time")
require("double-throttled the renderer" in WORKER and "sleep_for(target - spent)" not in WORKER,
        "the worker must not apply a second frame wait that halves the selected FPS cap")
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
require("android_upstream_initialize_gamma();" in GAME,
        "Android must initialize the upstream gamma ramp after RenderWare opens")
require("switch (gGameState)" in GAME and "case GS_INIT_FRONTEND:" in GAME and
        "case GS_FRONTEND:" in GAME and "case GS_INIT_PLAYING_GAME:" in GAME and
        "case GS_PLAYING_GAME:" in GAME,
        "Android game loop must mirror the upstream one-state-per-turn switch")
require("if (!CGame::InitialiseCoreDataAfterRW())" not in GAME,
        "core-data return value must not be treated as a fatal startup result")
require("gGameState = GS_INIT_FRONTEND;" in GAME, "startup must enter the upstream frontend state")
require("RsEventHandler(rsFRONTENDIDLE, nullptr)" in GAME, "frontend must render through rsFRONTENDIDLE")
require("CLoadingScreen::DoPCTitleFadeOut()" in GAME, "frontend transition must fade out the loading screen")
PLATFORM = (CPP / "android_upstream_platform.cpp").read_text()
require("gtasaGameGamma.setGamma(FrontEndMenuManager.m_field3c / BRIGHTNESS_GAMMA_SCALE, true)" in PLATFORM,
        "Android frontend exit must restore the configured gamma ramp")
require("camera_show_calls.fetch_add" in PLATFORM, "camera raster submissions must be counted")
require("camera_begin_success.fetch_add" in PLATFORM, "successful camera begins must be counted")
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

KEYBOARD = (ROOT / "app/src/main/java/com/matrix/gtasan/PcKeyboardView.kt").read_text()
require("DRAG TO MOVE" in KEYBOARD and "translationX" in KEYBOARD,
        "PC keyboard overlay must be movable")
require("pinchDistance" in KEYBOARD and "scaleX = next" in KEYBOARD,
        "PC keyboard overlay must support touch resizing")
require('"PC KEYS"' in ACTIVITY and '"PAD"' in ACTIVITY,
        "gameplay must expose independent optional keyboard and touch-pad toggles")
require("setKeyboardKeys" in ACTIVITY and '"W"' in ACTIVITY and '"SPACE"' in ACTIVITY,
        "PC keyboard keys must feed the combined virtual input state")

print("PASS: Android SurfaceView -> EGL/GLES3 -> sa_modern Game Core, plus movable PC keyboard and touch controls")
