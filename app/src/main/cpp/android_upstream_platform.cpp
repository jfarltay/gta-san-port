#include "precompiled.h"
#include <windows.h>
#include "platform.h"
#include "skeleton/platform.h"
#include "skeleton/skeleton.h"
#include "sa_modern_android_compat.h"
#include "win/osw.h"
#include "win/GameState.h"
#include "FrontEnd/Frontend.h"
#include "Text/text.h"
#include "android_platform_services.h"
#include "android_host.h"
#include "android_render_diagnostics.h"
#include <android/native_window.h>
#include <android/log.h>
// windows.h defines MoveMemory as a 3-argument macro, which collides with
// CMemoryMgr::MoveMemory overload declarations. Preserve the Win32 macro for
// later platform headers, but hide it while parsing MemoryMgr.h.
#pragma push_macro("MoveMemory")
#undef MoveMemory
#include "RwStuff/MemoryMgr.h"
#pragma pop_macro("MoveMemory")

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <ctime>
#include <cstdint>
#include <cinttypes>
#include "pads.h"
#include "win/win.h"

// Minimal Win32 type compatibility required by the upstream platform declarations.
// Android does not provide DirectInput or the D3D9 gamma-ramp typedef.
#ifndef REG_SZ
#define REG_SZ 1
#endif

#ifndef GTASAN_ANDROID_D3D_GAMMA_RAMP_DEFINED
#define GTASAN_ANDROID_D3D_GAMMA_RAMP_DEFINED
struct _D3DGAMMARAMP {
    WORD red[256];
    WORD green[256];
    WORD blue[256];
};
typedef struct _D3DGAMMARAMP D3DGAMMARAMP;
#endif

// DIMOUSESTATE2 is already declared by upstream dinput.h.

int32 PC_Scratch[4096] = {};
RwInt32 nPadsEnumerated = 0;
uint32 gGameState = 0;
CGamma gtasaGameGamma;
// Android does not expose the desktop DirectInput mouse. Touch and virtual-pad
// input are supplied by the Android host; keep the shared platform state valid.
psGlobalType PsGlobal = {};
bool8 bGammaSaved = false;
D3DGAMMARAMP savedGamma = {};
unsigned long long portRateCdWait = 0;
unsigned long long portRateCdBytes = 0;
unsigned portRateCdReads = 0;

unsigned long long PortNanoseconds() {
    timespec value{};
    if (clock_gettime(CLOCK_MONOTONIC, &value) != 0) return 0;
    return static_cast<unsigned long long>(value.tv_sec) * 1000000000ull +
           static_cast<unsigned long long>(value.tv_nsec);
}

LONG ReadRegistryValue(const char* name, void* data, DWORD* type, DWORD size) {
    if (!name || !data || size == 0) return -1;
    if (!PortSettingsGetString("GTA:San Andreas", name, static_cast<char*>(data), size)) return -1;
    if (type) *type = REG_SZ;
    return 0;
}

void psFatalErrorMessage(const RwChar* message) {
    const char* detail = message ? message : "(no message)";
    // Android logcat is retained in the device crash report; stderr alone is
    // frequently unavailable when a native fatal error terminates the app.
    __android_log_print(ANDROID_LOG_FATAL, "GTASAN_FATAL",
                        "Upstream game fatal error: %s", detail);
    std::fprintf(stderr, "GTA fatal error: %s\n", detail);
    std::fflush(stderr);
    std::abort();
}

RwInt32 j__RwEngineGetNumVideoModes() { return RwEngineGetNumVideoModes(); }
RwUInt8 isCurrentModeFullscreen() { return 0; }
void PortDescribeAddress(const void* address, char* text, unsigned size) {
    if (text && size) std::snprintf(text, size, "%p", address);
}

CGamma::CGamma() = default;
CGamma::~CGamma() = default;

extern void PortRendererSetGammaRamp(const unsigned short* red,
                                     const unsigned short* green,
                                     const unsigned short* blue);
extern "C" char** arrayOfVideomode = nullptr;
static RwInt32 androidVideoModeSubsystem = -1;

void CGamma::init() {
    m_field0 = 1;
    m_field4 = 0.5f;
    m_field8 = -1000.0f;
    m_fieldc = 1000.0f;
}
void CGamma::setGamma(float value, bool apply) {
    value *= 0.7f;
    m_fieldc = value;
    if (value == m_field8 && !apply) return;
    m_field8 = value;
    unsigned short red[256], green[256], blue[256];
    const float exponent = 1.2f - value;
    for (int i = 0; i < 256; ++i) {
        const float normalized = (i + 1) / 256.0f;
        const unsigned short channel = static_cast<unsigned short>(
            std::pow(normalized, exponent) * 65535.0f);
        red[i] = green[i] = blue[i] = channel;
    }
    PortRendererSetGammaRamp(red, green, blue);
}

extern "C" char** GetVideoModeStringArray_() {
    const RwInt32 count = RwEngineGetNumVideoModes();
    if (arrayOfVideomode) {
        for (RwInt32 i = 0; i < count; ++i) std::free(arrayOfVideomode[i]);
        std::free(arrayOfVideomode);
        arrayOfVideomode = nullptr;
    }
    androidVideoModeSubsystem = RwEngineGetCurrentSubSystem();
    arrayOfVideomode = static_cast<char**>(std::calloc(
        static_cast<std::size_t>(count > 0 ? count : 1), sizeof(char*)));
    if (!arrayOfVideomode) return nullptr;
    for (RwInt32 i = 0; i < count; ++i) {
        RwVideoMode mode{};
        if (RwEngineGetVideoModeInfo(&mode, i) &&
            mode.width >= 320 && mode.height >= 240) {
            arrayOfVideomode[i] = static_cast<char*>(std::calloc(64, 1));
            if (arrayOfVideomode[i])
                std::snprintf(arrayOfVideomode[i], 64, "%lu X %lu X %lu",
                    static_cast<unsigned long>(mode.width),
                    static_cast<unsigned long>(mode.height),
                    static_cast<unsigned long>(mode.depth));
        }
    }
    return arrayOfVideomode;
}

extern "C" void CSettings__SetCurrentVideoMode(RwInt32 mode) {
    if (mode < 0 || mode >= RwEngineGetNumVideoModes()) return;
    if (!RwEngineSetVideoMode(mode)) return;
    RwVideoMode info{};
    if (RwEngineGetVideoModeInfo(&info, RwEngineGetCurrentVideoMode())) {
        RwRect rect{0, 0, info.width, info.height};
        RsEventHandler(rsCAMERASIZE, &rect);
    }
}
int32 MenuGetNumDisplays() { return 1; }
int32 MenuGetDisplayInUse() { return 0; }
void MenuGetDisplayName(int32, char* name, int32 size) {
    if (name && size > 0) std::snprintf(name, static_cast<std::size_t>(size), "Android Display");
}
void MenuSetDisplay(int32) {}
extern "C" BOOL WINAPI ClientToScreen(HWND, LPPOINT) { return TRUE; }
extern "C" BOOL WINAPI SetCursorPos(int x, int y) {
    PortWindowWarpMouse(x, y);
    return TRUE;
}

bool ReadRegistryNumber(const char* name, int32* value) {
    if (!name || !value) return false;
    *value = 0;
    return false;
}
long WriteRegistryString(const char*, const char*) { return 0; }

RwMemoryFunctions androidMemoryFunctions = {
    CMemoryMgr::Malloc, CMemoryMgr::Free, CMemoryMgr::Realloc, CMemoryMgr::Calloc
};
RwMemoryFunctions* psGetMemoryFunctions() { return &androidMemoryFunctions; }
RwBool psInitialize() {
    // The upstream Win32 platform layer expects PSGLOBAL() to address this object.
    RsGlobal.ps = &PsGlobal;
    PsGlobal.m_field0 = gtasan::android_host::acquire_surface();
    if (!PsGlobal.m_field0) {
        RsGlobal.ps = nullptr;
        return FALSE;
    }

    // Match the upstream platform startup: settings are loaded before the
    // frontend state is entered, and the text subsystem starts unloaded.
    gGameState = GS_START_UP;
    FrontEndMenuManager.LoadSettings();
    TheText.Unload(false);
    return TRUE;
}
RwImage* psGrabScreen(RwCamera*) { return nullptr; }
void psErrorMessage(const RwChar* message) {
    const char* detail = message ? message : "(no message)";
    __android_log_print(ANDROID_LOG_ERROR, "GTASAN_GameCore", "%s", detail);
    std::fprintf(stderr, "GTA error: %s\n", detail);
}
void psWarningMessage(const RwChar* message) {
    const char* detail = message ? message : "(no message)";
    __android_log_print(ANDROID_LOG_WARN, "GTASAN_GameCore", "%s", detail);
    std::fprintf(stderr, "GTA warning: %s\n", detail);
}

RwUInt32 psTimer() {
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    return static_cast<RwUInt32>(ms & 0xffffffffu);
}
void psWindowSetText(const RwChar* text) { PortWindowSetTitle(text ? text : "GTA: San Andreas"); }
RwChar psPathGetSeparator() { return '/'; }
void psCameraShowRaster(RwCamera* camera) {
    using namespace gtasan::android_render_diagnostics;
    camera_show_calls.fetch_add(1, std::memory_order_relaxed);
    if (!camera) {
        camera_null_calls.fetch_add(1, std::memory_order_relaxed);
        std::fprintf(stderr, "GTA render: psCameraShowRaster received a null camera\\n");
        return;
    }
    RwCameraShowRaster(camera, PSGLOBAL(m_field0), rwRASTERFLIPWAITVSYNC);
}
RwBool psCameraBeginUpdate(RwCamera* camera) {
    using namespace gtasan::android_render_diagnostics;
    camera_begin_calls.fetch_add(1, std::memory_order_relaxed);
    if (!camera) {
        camera_null_calls.fetch_add(1, std::memory_order_relaxed);
        camera_begin_failures.fetch_add(1, std::memory_order_relaxed);
        return FALSE;
    }
    RwRaster* raster = camera->frameBuffer;
    camera_raster_width.store(raster ? static_cast<std::uint64_t>(raster->width) : 0,
                              std::memory_order_relaxed);
    camera_raster_height.store(raster ? static_cast<std::uint64_t>(raster->height) : 0,
                               std::memory_order_relaxed);
    const bool began = RwCameraBeginUpdate(camera) != nullptr;
    if (began)
        camera_begin_success.fetch_add(1, std::memory_order_relaxed);
    else
        camera_begin_failures.fetch_add(1, std::memory_order_relaxed);
    return began ? TRUE : FALSE;
}
RwBool psAlwaysOnTop(RwBool) { return FALSE; }
void psMouseSetVisibility(RwBool) {}
void psMouseSetPos(RwV2d*) {}
RwBool psSelectDevice() { return TRUE; }
RwBool psInstallFileSystem() { return TRUE; }
// GLES2 handles texture formats through the Android renderer; do not advertise D3D9-native texture support.
RwBool psNativeTextureSupport() { return FALSE; }
void psPathnameDestroy(RwChar* buffer) { std::free(buffer); }
RwChar* psPathnameCreate(const RwChar* source) {
    if (!source) return nullptr;
    const std::size_t length = std::strlen(source) + 1;
    auto* result = static_cast<RwChar*>(std::malloc(length));
    if (result) std::memcpy(result, source, length);
    return result;
}
void android_upstream_initialize_gamma() {
    gtasaGameGamma.init();
}

void android_upstream_restore_frontend_gamma() {
    gtasaGameGamma.setGamma(FrontEndMenuManager.m_field3c / BRIGHTNESS_GAMMA_SCALE, true);
}

void psTerminate() {
    if (PsGlobal.m_field0) {
        ANativeWindow_release(static_cast<ANativeWindow*>(PsGlobal.m_field0));
        PsGlobal.m_field0 = nullptr;
    }
    RsGlobal.ps = nullptr;
}

int PortWindowGetVideoModes(PortVideoMode* modes, int maxModes) {
    if (!modes || maxModes <= 0) return 0;
    modes[0] = {800, 600, 32, true, 60};
    return 1;
}
void PortWindowSetVideoMode(const PortVideoMode&) {}
void PortPadRumble(int, unsigned short, unsigned short, unsigned) {}
void diPadInit() { nPadsEnumerated = 0; }

// Android input and lifecycle events are delivered by the Java/native host bridge.
// The upstream desktop message pump is intentionally not linked into the Android target.
void MessageLoop() {}
