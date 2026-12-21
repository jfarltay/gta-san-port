#include "android_game_lifecycle.h"

#include <mutex>

namespace gtasan::android_game_lifecycle {
namespace {
std::mutex g_mutex;
Hooks g_hooks{};
bool g_hooks_installed = false;
bool g_platform_initialized = false;
bool g_renderware_initialized = false;
bool g_game_initialized = false;
State g_state = State::kWaitingForPlatform;
}

bool install_hooks(const Hooks& hooks) {
    if (!hooks.initialize_platform || !hooks.initialize_renderware ||
        !hooks.initialize_game || !hooks.process_and_render_frame ||
        !hooks.shutdown_renderware || !hooks.shutdown_game) {
        return false;
    }
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_state == State::kInitializing || g_state == State::kRunning) return false;
    g_hooks = hooks;
    g_hooks_installed = true;
    g_state = State::kReady;
    return true;
}

bool start(int width, int height, void* native_display) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_hooks_installed) {
        g_state = State::kWaitingForPlatform;
        return false;
    }
    if (g_state == State::kRunning) return true;
    if (g_state == State::kInitializing || g_state == State::kStopped ||
        width <= 0 || height <= 0 || native_display == nullptr) return false;

    g_state = State::kInitializing;
    if (!g_platform_initialized) {
        if (!g_hooks.initialize_platform()) {
            g_state = State::kFailed;
            return false;
        }
        g_platform_initialized = true;
    }
    if (!g_renderware_initialized) {
        if (!g_hooks.initialize_renderware(width, height, native_display)) {
            g_state = State::kFailed;
            return false;
        }
        g_renderware_initialized = true;
    }
    if (!g_game_initialized) {
        if (!g_hooks.initialize_game()) {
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
    g_hooks.process_and_render_frame();
}

void surface_lost() {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_state == State::kRunning) {
        // RenderWare owns surface-bound resources. Keep the initialized game
        // core alive and rebuild only the renderer when Android gives us a new surface.
        if (g_renderware_initialized) g_hooks.shutdown_renderware();
        g_renderware_initialized = false;
        g_state = State::kReady;
    }
}

void shutdown() {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_renderware_initialized) g_hooks.shutdown_renderware();
    g_renderware_initialized = false;
    if (g_game_initialized) g_hooks.shutdown_game();
    g_game_initialized = false;
    g_platform_initialized = false;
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
