#include "android_upstream_game.h"

#include "android_egl.h"
#include "android_platform_services.h"
#include "game_data_mount.h"

#include <Core/Game.h>
#include <Core/Main.h>
#include <Core/Timer.h>
#include <skeleton/skeleton.h>
#include <FrontEnd/loadingscreen.h>
#include <Audio/AudioEngine.h>
#include <FrontEnd/Frontend.h>
#include <win/GameState.h>

#include <android/log.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>
#include <unistd.h>

extern char* InitUserDirectories();
extern uint32 gGameState;
extern void psTerminate();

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

bool initialize(int width, int height) {
    if (initialized && rw_initialized && android_egl::ready()) return true;
    if (initialized || rw_initialized) terminate_partial();

    if (width <= 0 || height <= 0) {
        set_error("Invalid Android surface dimensions");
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

    set_stage("Creating RenderWare and GLES2 renderer");
    if (RsEventHandler(rsRWINITIALIZE, nullptr) == rsEVENTERROR) {
        char detail[256];
        std::snprintf(detail, sizeof(detail), "sa_modern RenderWare/GLES2 initialization failed: %.150s",
                      android_egl::last_error());
        set_error(detail);
        terminate_partial();
        return false;
    }
    rw_initialized = true;

    set_stage("Configuring game camera");
    RwRect rect{0, 0, width, height};
    if (RsEventHandler(rsCAMERASIZE, &rect) == rsEVENTERROR) {
        set_error("sa_modern camera-size event failed");
        terminate_partial();
        return false;
    }

    set_stage("Initializing game essentials");
    if (!CGame::InitialiseEssentialsAfterRW()) {
        set_error("CGame::InitialiseEssentialsAfterRW failed");
        terminate_partial();
        return false;
    }
    set_stage("Initializing core game data");
    if (!CGame::InitialiseCoreDataAfterRW()) {
        set_error("CGame::InitialiseCoreDataAfterRW failed");
        terminate_partial();
        return false;
    }

    // The loading screen uses initialized text, fonts and core game services.
    // Starting it before these systems are ready can leave the Android surface black.
    set_stage("Preparing GTA loading screen");
    CLoadingScreen::Init(true);
    CLoadingScreen::DoPCTitleFadeIn();

    gGameState = GS_INIT_PLAYING_GAME;
    set_stage("Loading DATA/GTA.DAT and initializing the game world");
    InitialiseGame();
    gGameState = GS_PLAYING_GAME;
    FrontEndMenuManager.m_MainMenu = false;
    set_stage("Starting post-load audio");
    AudioEngine.InitialisePostLoading();

    if (!android_egl::ready()) {
        set_error("RenderWare initialized without a current Android EGL context");
        terminate_partial();
        return false;
    }

    set_stage("sa_modern Game Core running");
    return true;
}

bool frame() {
    if (!initialized || !rw_initialized || !android_egl::ready()) {
        set_error("Frame requested before Game Core and EGL initialization completed");
        return false;
    }
    const RsEventStatus status = RsEventHandler(rsIDLE, reinterpret_cast<void*>(1));
    if (status == rsEVENTERROR || RsGlobal.quit) {
        set_error(RsGlobal.quit ? "sa_modern requested application quit" :
                                  "sa_modern rsIDLE returned rsEVENTERROR");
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

}  // namespace gtasan::android_upstream_game
