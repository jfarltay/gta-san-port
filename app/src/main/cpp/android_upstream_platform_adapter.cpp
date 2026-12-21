// Android implementations for the remaining upstream PC platform entry points.
#include <rwcore.h>
#include <rwplcore.h>
#include "Core/UserSettings.h"
#include "skeleton/platform.h"
#include "platform.h"
#include "skeleton/skeleton.h"
#include "win/win.h"

#include <android/log.h>

namespace {
constexpr const char* kTag = "GTASAN_PlatformAdapter";
}

void psWindowSetText(const RwChar* text) {
    __android_log_print(ANDROID_LOG_DEBUG, kTag, "Window title: %s", text ? text : "");
}

void psMouseSetPos(RwV2d*) {}
void psMouseSetVisibility(RwBool) {}

RwBool psCameraBeginUpdate(RwCamera* camera) {
    return camera && RwCameraBeginUpdate(camera) ? TRUE : FALSE;
}

void psCameraShowRaster(RwCamera* camera) {
    if (camera) RwCameraShowRaster(camera, nullptr, rwRASTERFLIPWAITVSYNC);
}

RwBool psAlwaysOnTop(RwBool) { return TRUE; }
RwBool psSelectDevice() { return TRUE; }
RwImage* psGrabScreen(RwCamera*) { return nullptr; }

// The Android build stores the old registry settings in the portable sa.ini.
bool ReadRegistryNumber(const char* name, int32* value) {
    if (!name || !value) return false;
    return PortSettingsGetInt("GTA:San Andreas", name, value);
}
