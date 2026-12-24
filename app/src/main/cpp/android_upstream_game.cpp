#include "android_upstream_game.h"

#include "android_egl.h"
#include "android_platform_services.h"
#include "game_data_mount.h"
#include "android_render_diagnostics.h"
#include "engine_input.h"

#include <Core/Game.h>
#include <Core/Main.h>
#include <Core/Pad.h>
#include <Core/Timer.h>
#include <skeleton/skeleton.h>
#include <FrontEnd/loadingscreen.h>
#include <Audio/AudioEngine.h>
#include <FrontEnd/Frontend.h>
#include <win/GameState.h>

#include <android/log.h>
#include <algorithm>
#include <android/native_window.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>
#include <unistd.h>

extern char* InitUserDirectories();
extern uint32 gGameState;
extern void psTerminate();
extern void android_upstream_restore_frontend_gamma();
extern void android_upstream_initialize_gamma();

namespace gtasan::android_upstream_game {
namespace {
constexpr const char* kTag = "GTASAN_GameCore";
bool initialized = false;
bool rw_initialized = false;
char error_text[256] = "Game Core not initialized";

void set_stage(const char* message) {
    std::snprintf(error_text, sizeof(error_text), "%s", message ? message : "starting upstream game");
    __android_log_print(ANDROID_LOG_INFO, kTag, "Startup: %s", error_text);
}

void set_error(const char* message) {
    std::snprintf(error_text, sizeof(error_text), "%s", message ? message : "unknown upstream error");
    __android_log_print(ANDROID_LOG_ERROR, kTag, "%s", error_text);
}

void terminate_partial() {
    // Keep EGL current until RenderWare and the upstream platform release resources.
    if (rw_initialized) {
        RsEventHandler(rsRWTERMINATE, nullptr);
        rw_initialized = false;
    }
    if (initialized) {
        RsEventHandler(rsTERMINATE, nullptr);
        initialized = false;
        psTerminate();
    }
    android_egl::destroy();
}
}  // namespace

bool initialize(ANativeWindow* window, int width, int height) {
    if (initialized && rw_initialized && android_egl::ready()) return true;
    if (initialized || rw_initialized) terminate_partial();

    if (width <= 0 || height <= 0) {
        set_error("Invalid Android surface dimensions");
        return false;
    }
    if (!window) {
        set_error("Android native window is unavailable");
        return false;
    }
    if (!android_platform::ready()) {
        set_error("Android platform services are not initialized");
        return false;
    }
    if (!game_data_mount::is_mounted()) {
        set_error("Import and mount a valid GTA San Andreas PC data folder first");
        return false;
    }

    // Use the upstream port's direct-play mode on Android so first launch
    // reaches the world without relying on desktop startup-menu input.
    if (setenv("GTASA_PORT_PLAY", "1", 1) != 0) {
        set_error("Cannot enable upstream direct-to-game startup");
        return false;
    }

    set_stage("Preparing GTA data paths");
    const std::string data_root = game_data_mount::root();
    if (data_root.empty() || chdir(data_root.c_str()) != 0) {
        set_error("Cannot set the upstream game data directory");
        return false;
    }
    if (setenv("GTASA_DATA", data_root.c_str(), 1) != 0) {
        set_error("Cannot configure GTASA_DATA");
        return false;
    }

    char* user_directory = InitUserDirectories();
    if (!user_directory || !*user_directory ||
        setenv("GTASA_USER_DIR", user_directory, 1) != 0) {
        set_error("Cannot configure the GTA user directory");
        return false;
    }

    set_stage("Creating Android EGL ES3 context and window surface");
    if (!android_egl::create(window)) {
        char detail[256];
        std::snprintf(detail, sizeof(detail), "Android EGL initialization failed: %.180s",
                      android_egl::last_error());
        set_error(detail);
        return false;
    }

    set_stage("Initializing sa_modern platform");
    if (RsEventHandler(rsINITIALIZE, nullptr) == rsEVENTERROR) {
        set_error("sa_modern rsINITIALIZE failed");
        terminate_partial();
        return false;
    }
    initialized = true;

    RsGlobal.screenWidth = width;
    RsGlobal.screenHeight = height;
    RsGlobal.maxFPS = 60;

    set_stage("Creating RenderWare and GLES3 renderer");
    if (RsEventHandler(rsRWINITIALIZE, nullptr) == rsEVENTERROR) {
        char detail[256];
        std::snprintf(detail, sizeof(detail), "sa_modern RenderWare/GLES2 initialization failed: %.150s",
                      android_egl::last_error());
        set_error(detail);
        terminate_partial();
        return false;
    }
    rw_initialized = true;

    // Match osw_linux.cpp: gamma state is initialized after RenderWare opens
    // and before the frontend/loading sequence can change the brightness ramp.
    android_upstream_initialize_gamma();


    set_stage("Configuring game camera");
    RwRect rect{0, 0, width, height};
    if (RsEventHandler(rsCAMERASIZE, &rect) == rsEVENTERROR) {
        set_error("sa_modern camera-size event failed");
        terminate_partial();
        return false;
    }

    // Match sa_modern's native startup order: the loading screen is initialized
    // before the post-RenderWare game services, not after core-data setup.
    set_stage("Preparing GTA loading screen");
    CLoadingScreen::Init(true);
    CLoadingScreen::DoPCTitleFadeIn();

    set_stage("Initializing game essentials");
    if (!CGame::InitialiseEssentialsAfterRW()) {
        set_error("CGame::InitialiseEssentialsAfterRW failed");
        terminate_partial();
        return false;
    }

    // sa_modern's Linux startup intentionally ignores this function's bool:
    // its decompiled return convention is inverted for a successful IK init.
    // Treating false as fatal prevented the frontend from ever being entered.
    set_stage("Initializing core game data");
    CGame::InitialiseCoreDataAfterRW();

    // Enter the same frontend state used by the upstream startup state machine.
    // The menu is rendered by rsFRONTENDIDLE; a game world is started only after
    // the frontend's New Game/Load selection.
    FrontEndMenuManager.m_field33 = true;
    FrontEndMenuManager.m_MainMenu = true;
    gGameState = GS_INIT_FRONTEND;

    if (!android_egl::ready()) {
        set_error("RenderWare initialized without a current Android EGL context");
        terminate_partial();
        return false;
    }

    set_stage("sa_modern Game Core running");
    return true;
}

namespace {
void apply_android_input_to_game() {
    CPad* pad = CPad::GetPad(0);
    if (!pad) return;

    const auto input = gtasan::engine_input::read();
    auto& state = pad->PCTempJoyState;
    state.Clear();

    state.LeftStickX = static_cast<int16>(input.move_x * PAD_STICK_RANGE);
    state.LeftStickY = static_cast<int16>(-input.move_y * PAD_STICK_RANGE);
    state.RightStickX = static_cast<int16>(std::clamp(input.look_x / 8.0f, -1.0f, 1.0f) * PAD_STICK_RANGE);
    state.RightStickY = static_cast<int16>(std::clamp(-input.look_y / 8.0f, -1.0f, 1.0f) * PAD_STICK_RANGE);

    const auto down = [mask = input.buttons](unsigned bit) {
        return (mask & (1u << bit)) != 0 ? PAD_BUTTON_DOWN : 0;
    };
    state.ButtonCross = down(0);
    state.ButtonCircle = down(1);
    state.LeftShoulder1 = down(2);
    state.LeftShoulder2 = down(3);
    state.RightShoulder1 = down(4);
    state.Start = down(5);
    state.Select = down(6);
    state.ButtonTriangle = down(7);
    state.ButtonSquare = down(8);
}
}  // namespace

bool frame() {
    if (!initialized || !rw_initialized || !android_egl::ready()) {
        set_error("Frame requested before Game Core and EGL initialization completed");
        return false;
    }
    gtasan::android_render_diagnostics::game_frames.fetch_add(1, std::memory_order_relaxed);
    gtasan::android_render_diagnostics::current_game_state.store(
        static_cast<std::uint64_t>(gGameState), std::memory_order_relaxed);
    apply_android_input_to_game();

    // Keep the upstream osw_linux.cpp switch semantics exactly: INIT_FRONTEND,
    // FRONTEND, INIT_PLAYING_GAME and PLAYING_GAME each advance on separate
    // turns. The previous chained-if implementation could initialize the world
    // and call rsIDLE again in the same turn, unlike the tested upstream loop.
    RsEventStatus status = rsEVENTNOTPROCESSED;
    switch (gGameState) {
        case GS_INIT_FRONTEND:
            gGameState = GS_FRONTEND;
            gtasan::android_render_diagnostics::current_game_state.store(
                static_cast<std::uint64_t>(gGameState), std::memory_order_relaxed);
            CLoadingScreen::DoPCTitleFadeOut();
            set_stage("GTA frontend initialized; rendering main menu");
            break;

        case GS_FRONTEND:
            gtasan::android_render_diagnostics::frontend_frames.fetch_add(1, std::memory_order_relaxed);
            status = RsEventHandler(rsFRONTENDIDLE, nullptr);

            // Mirror upstream GTASA_PORT_PLAY and the menu's own exit path.
            // Both the user pause and the PC gamma ramp must be restored.
            if (std::getenv("GTASA_PORT_PLAY") && FrontEndMenuManager.m_field5c) {
                FrontEndMenuManager.m_field5c = false;
                CTimer::EndUserPause();
                android_upstream_restore_frontend_gamma();
            }

            if (FrontEndMenuManager.m_field5c && !FrontEndMenuManager.WantsToLoad)
                break;

            gGameState = GS_INIT_PLAYING_GAME;
            gtasan::android_render_diagnostics::current_game_state.store(
                static_cast<std::uint64_t>(gGameState), std::memory_order_relaxed);
            // The upstream loop yields here for a new game; a load request
            // falls through to INIT_PLAYING_GAME in this same turn.
            if (!FrontEndMenuManager.WantsToLoad)
                break;
            [[fallthrough]];

        case GS_INIT_PLAYING_GAME:
            set_stage("Starting GTA world through upstream InitialiseGame");
            AudioEngine.StartLoadingTune();
            InitialiseGame();
            gGameState = GS_PLAYING_GAME;
            gtasan::android_render_diagnostics::current_game_state.store(
                static_cast<std::uint64_t>(gGameState), std::memory_order_relaxed);
            FrontEndMenuManager.m_MainMenu = false;
            AudioEngine.InitialisePostLoading();
            set_stage("GTA world initialized; entering gameplay frame loop");
            break;

        case GS_PLAYING_GAME:
            gtasan::android_render_diagnostics::gameplay_frames.fetch_add(1, std::memory_order_relaxed);
            status = RsEventHandler(rsIDLE, reinterpret_cast<void*>(1));
            break;

        default:
            set_error("Unexpected GTA startup state; cannot advance frontend/game loop");
            return false;
    }

    if (status == rsEVENTERROR || RsGlobal.quit) {
        set_error(RsGlobal.quit ? "sa_modern requested application quit" :
                  (gGameState == GS_FRONTEND ? "sa_modern rsFRONTENDIDLE returned rsEVENTERROR" :
                                               "sa_modern rsIDLE returned rsEVENTERROR"));
        return false;
    }
    return true;
}

void shutdown() {
    terminate_partial();
}

const char* last_error() {
    return error_text;
}

void report_exception(const char* stage, const char* detail) {
    char message[256];
    std::snprintf(message, sizeof(message), "%s: %.180s",
                  stage ? stage : "Native game exception",
                  detail ? detail : "unknown C++ exception");
    set_error(message);
}

}  // namespace gtasan::android_upstream_game
