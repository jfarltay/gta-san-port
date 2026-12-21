#include "android_game_lifecycle.h"

#include <mutex>

namespace gtasan::android_game_lifecycle {
namespace {
std::mutex g_mutex;
Hooks g_hooks{};
bool g_hooks_installed = false;
State g_state = State::kWaitingForPlatform;
}

bool install_hooks(const Hooks& hooks) {
    if (!hooks.initialize_before_renderware || !hooks.attach_plugins ||
        !hooks.initialize_renderware || !hooks.initialize_game ||
        !hooks.process_game || !hooks.render_scene ||
        !hooks.shutdown_renderware || !hooks.final_shutdown) {
        return false;
    }
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_state == State::kInitializing || g_state == State::kRunning) return false;
    g_hooks = hooks;
    g_hooks_installed = true;
    g_state = State::kReady;
    return true;
}

bool start(int width, int height) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_hooks_installed) {
        g_state = State::kWaitingForPlatform;
        return false;
    }
    if (g_state == State::kRunning) return true;
    if (g_state == State::kInitializing || g_state == State::kStopped ||
        width <= 0 || height <= 0) return false;

    g_state = State::kInitializing;
    if (!g_hooks.initialize_before_renderware() ||
        !g_hooks.attach_plugins() ||
        !g_hooks.initialize_renderware(width, height) ||
        !g_hooks.initialize_game("DATA\\\\GTA.DAT")) {
        g_state = State::kFailed;
        return false;
    }
    g_state = State::kRunning;
    return true;
}

void frame() {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_state != State::kRunning) return;
    g_hooks.process_game();
    g_hooks.render_scene();
}

void surface_lost() {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_state == State::kRunning) {
        // Keep the game instance alive across a transient Android surface loss.
        // The Android renderer must recreate its RenderWare device before frames resume.
        g_state = State::kReady;
    }
}

void shutdown() {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_state == State::kRunning || g_state == State::kFailed) {
        g_hooks.shutdown_renderware();
        g_hooks.final_shutdown();
    }
    g_state = g_hooks_installed ? State::kReady : State::kStopped;
}

State state() {
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state;
}

const char* state_name() {
    switch (state()) {
        case State::kWaitingForPlatform: return "waiting-for-platform";
        case State::kReady: return "ready";
        case State::kInitializing: return "initializing";
        case State::kRunning: return "running";
        case State::kFailed: return "failed";
        case State::kStopped: return "stopped";
    }
    return "unknown";
}

}  // namespace gtasan::android_game_lifecycle
