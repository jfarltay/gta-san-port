#include "android_game_lifecycle.h"

#include <mutex>

namespace gtasan::android_game_lifecycle {
namespace {
std::mutex g_mutex;
Hooks g_hooks{};
bool g_hooks_installed = false;
bool g_core_initialized = false;
bool g_plugins_attached = false;
bool g_rw_engine_initialized = false;
bool g_renderware_initialized = false;
bool g_game_initialized = false;
State g_state = State::kWaitingForPlatform;
}

bool install_hooks(const Hooks& hooks) {
    if (!hooks.initialize_before_renderware || !hooks.initialize_rw_engine ||
        !hooks.attach_plugins || !hooks.initialize_renderware || !hooks.initialize_game ||
        !hooks.process_game || !hooks.render_scene ||
        !hooks.shutdown_renderware || !hooks.shutdown_rw_engine || !hooks.final_shutdown) {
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
    if (!g_core_initialized) {
        if (!g_hooks.initialize_before_renderware()) {
            g_state = State::kFailed;
            return false;
        }
        g_core_initialized = true;
    }
    if (!g_rw_engine_initialized) {
        if (!g_hooks.initialize_rw_engine()) {
            g_state = State::kFailed;
            return false;
        }
        g_rw_engine_initialized = true;
    }
    if (!g_plugins_attached) {
        if (!g_hooks.attach_plugins()) {
            g_state = State::kFailed;
            return false;
        }
        g_plugins_attached = true;
    }
    if (!g_renderware_initialized) {
        if (!g_hooks.initialize_renderware(width, height)) {
            g_state = State::kFailed;
            return false;
        }
        g_renderware_initialized = true;
    }
    if (!g_game_initialized) {
        if (!g_hooks.initialize_game("DATA\\GTA.DAT")) {
            g_state = State::kFailed;
            return false;
        }
        g_game_initialized = true;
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
        // Keep core game data alive; only release the surface-bound RenderWare device.
        if (g_renderware_initialized) g_hooks.shutdown_renderware();
        g_renderware_initialized = false;
        g_state = State::kReady;
    }
}

void shutdown() {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_renderware_initialized) g_hooks.shutdown_renderware();
    g_renderware_initialized = false;
    if (g_rw_engine_initialized) g_hooks.shutdown_rw_engine();
    g_rw_engine_initialized = false;
    if (g_game_initialized) g_hooks.final_shutdown();
    g_game_initialized = false;
    g_plugins_attached = false;
    g_core_initialized = false;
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
