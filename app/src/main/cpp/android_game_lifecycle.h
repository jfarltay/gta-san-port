#pragma once

namespace gtasan::android_game_lifecycle {

// These callbacks mirror sa_modern's lifecycle boundaries. Android-specific
// platform replacements must install the complete table before the game starts.
struct Hooks {
    bool (*initialize_before_renderware)();
    bool (*initialize_rw_engine)();
    bool (*attach_plugins)();
    bool (*initialize_renderware)(int width, int height);
    bool (*initialize_game)(const char* data_file);
    void (*process_game)();
    void (*render_scene)();
    void (*shutdown_renderware)();
    void (*shutdown_rw_engine)();
    void (*final_shutdown)();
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
bool start(int width, int height);
void frame();
void surface_lost();
void shutdown();
State state();
const char* state_name();

}  // namespace gtasan::android_game_lifecycle
