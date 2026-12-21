#pragma once

namespace gtasan { namespace android_game_lifecycle {

// Mirrors the actual sa_modern event loop: rsINITIALIZE, rsRWINITIALIZE,
// CGame::Initialise, Idle(TRUE), rsRWTERMINATE, and rsTERMINATE.
struct Hooks {
    bool (*initialize_platform)();
    bool (*initialize_renderware)(int width, int height, void* native_display);
    bool (*initialize_game)();
    void (*process_and_render_frame)();
    void (*shutdown_renderware)();
    void (*shutdown_game)();
};

enum class State {
    kWaitingForPlatform,
    kReady,
    kInitializing,
    kRunning,
    kFailed,
    kStopped,
};

bool install_hooks(const Hooks& hooks);
bool start(int width, int height, void* native_display);
void frame();
void surface_lost();
void shutdown();
State state();
const char* state_name();

} }  // namespace gtasan::android_game_lifecycle
