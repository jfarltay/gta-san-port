// Concrete adapter for the pinned sa_modern lifecycle.
// This object is compiled for Android, but remains outside libgtasan_native
// until the Android RenderWare/window/file platform shims are link-complete.
#include "android_game_lifecycle.h"

#include "Core/Game.h"
#include "Core/Timer.h"
#include "skeleton/skeleton.h"

#include <cstdint>

void Idle(void* param);

namespace gtasan {
namespace android_upstream_lifecycle {
namespace {

bool initialize_platform() {
    return RsEventHandler(rsINITIALIZE, nullptr) == rsEVENTPROCESSED;
}

bool initialize_renderware(int width, int height, void* native_display) {
    if (native_display == nullptr || width <= 0 || height <= 0) return false;
    RsGlobal.screenWidth = width;
    RsGlobal.screenHeight = height;
    return RsEventHandler(rsRWINITIALIZE, native_display) == rsEVENTPROCESSED;
}

bool initialize_game() {
    CTimer::Initialise();
    return CGame::Initialise("DATA\\GTA.DAT");
}

void process_and_render_frame() {
    // Upstream Idle updates CTimer, runs CGame::Process and audio, builds the
    // render list, calls RenderScene, and finishes the frame presentation.
    Idle(reinterpret_cast<void*>(static_cast<std::uintptr_t>(1)));
}

void shutdown_renderware() {
    // Match Terminate3D without its PC-only D3D9 gamma-ramp branch.
    CGame::ShutdownRenderWare();
    RsRwTerminate();
}

void shutdown_game() {
    // Avoid the PC-only Discord presence callback in AppEventHandler(rsTERMINATE).
    CGame::FinalShutdown();
}

}  // namespace

bool install() {
    const android_game_lifecycle::Hooks hooks{
        initialize_platform,
        initialize_renderware,
        initialize_game,
        process_and_render_frame,
        shutdown_renderware,
        shutdown_game,
    };
    return android_game_lifecycle::install_hooks(hooks);
}

}  // namespace android_upstream_lifecycle
}  // namespace gtasan

extern "C" bool gtasan_android_install_upstream_lifecycle() {
    return gtasan::android_upstream_lifecycle::install();
}
