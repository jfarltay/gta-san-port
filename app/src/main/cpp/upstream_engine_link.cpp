#include "Game.h"
#include "Main.h"

namespace {
using GameFrameFunction = void (*)();

// Keep real upstream entry-point relocations in the Android shared library.
// This is deliberately a link/availability probe; initialization is not
// invoked until the Android platform services and RenderWare boot sequence
// are ready.
GameFrameFunction volatile g_game_process = &CGame::Process;
GameFrameFunction volatile g_game_render = &RenderScene;
}

extern "C" bool gtasan_upstream_engine_symbols_resolved() {
    return g_game_process != nullptr && g_game_render != nullptr;
}
