#include "precompiled.h"
#include "platform.h"
#include "skeleton/platform.h"
#define gamma gta_android_gamma
#include "win/osw.h"
#undef gamma
#include "android_platform_services.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

int32 PC_Scratch[4096] = {};
RwInt32 nPadsEnumerated = 0;

bool ReadRegistryNumber(const char* name, int32* value) {
    if (!name || !value) return false;
    *value = 0;
    return false;
}
long WriteRegistryString(const char*, const char*) { return 0; }

RwUInt32 psTimer() {
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    return static_cast<RwUInt32>(ms & 0xffffffffu);
}
void psWindowSetText(const RwChar* text) { PortWindowSetTitle(text ? text : "GTA: San Andreas"); }
RwChar psPathGetSeparator() { return '/'; }
void psCameraShowRaster(RwCamera*) { PortWindowSwap(true); }
RwBool psCameraBeginUpdate(RwCamera* camera) {
    return camera && RwCameraBeginUpdate(camera) != nullptr ? TRUE : FALSE;
}
RwBool psAlwaysOnTop(RwBool) { return FALSE; }
void psMouseSetVisibility(RwBool) {}
void psMouseSetPos(RwV2d*) {}
RwBool psSelectDevice() { return TRUE; }
void psPathnameDestroy(RwChar* buffer) { std::free(buffer); }
RwChar* psPathnameCreate(const RwChar* source) {
    if (!source) return nullptr;
    const std::size_t length = std::strlen(source) + 1;
    auto* result = static_cast<RwChar*>(std::malloc(length));
    if (result) std::memcpy(result, source, length);
    return result;
}
void psTerminate() {}

int PortWindowGetVideoModes(PortVideoMode* modes, int maxModes) {
    if (!modes || maxModes <= 0) return 0;
    modes[0] = {800, 600, 32, true, 60};
    return 1;
}
void PortWindowSetVideoMode(const PortVideoMode&) {}
void PortPadRumble(int, unsigned short, unsigned short, unsigned) {}
void diPadInit() { nPadsEnumerated = 0; }
