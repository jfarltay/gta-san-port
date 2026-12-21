// Native Android implementation of the RenderWare platform hooks.
// Keep the ABI compatible with the pinned sa_modern Linux port while routing
// presentation through the RenderWare device created by the game skeleton.

#include <rwcore.h>
#include <rwplcore.h>

#include "Core/Camera.h"
#include "Core/UserSettings.h"
#include "platform.h"
#include "skeleton/platform.h"
#include "skeleton/skeleton.h"
#include "win/win.h"

#include <android/log.h>
#include <cerrno>
#include <climits>
#include <cstdlib>

namespace {
constexpr char kTag[] = "GTASAN_PlatformAdapter";
}

void psWindowSetText(const RwChar* title) {
    __android_log_print(ANDROID_LOG_DEBUG, kTag, "Game title: %s",
                        title ? title : "");
}

void psMouseSetPos(RwV2d* position) {
    if (!position) return;
    PortWindowWarpMouse(static_cast<int>(position->x),
                        static_cast<int>(position->y));
}

void psMouseSetVisibility(RwBool visible) {
    PortWindowShowCursor(visible != FALSE);
}

RwBool psCameraBeginUpdate(RwCamera* camera) {
    // Use the camera supplied by the Android RenderWare caller. This avoids
    // depending on the desktop-only Scene global while preserving the hook ABI.
    return camera && RwCameraBeginUpdate(camera) ? TRUE : FALSE;
}

void psCameraShowRaster(RwCamera* camera) {
    if (!camera) return;
    // m_field0 is the RenderWare device context initialized by the skeleton.
    // Passing a null device here is not equivalent and can break presentation.
    RwCameraShowRaster(camera, PSGLOBAL(m_field0), rwRASTERFLIPWAITVSYNC);
}

RwBool psAlwaysOnTop(RwBool) {
    return TRUE;
}

RwBool psSelectDevice() {
    return TRUE;
}

RwImage* psGrabScreen(RwCamera* camera) {
    RwRaster* raster = camera ? RwCameraGetRaster(camera) : nullptr;
    if (!raster) return nullptr;

    const RwInt32 width = RwRasterGetWidth(raster);
    const RwInt32 height = RwRasterGetHeight(raster);
    if (width <= 0 || height <= 0) return nullptr;

    RwImage* image = RwImageCreate(width, height, 32);
    if (!image) return nullptr;
    if (!RwImageAllocatePixels(image) || !RwImageSetFromRaster(image, raster)) {
        RwImageDestroy(image);
        return nullptr;
    }
    return image;
}

// Android keeps the legacy graphics settings in the portable sa.ini.
bool ReadRegistryNumber(const char* name, int32* value) {
    if (!name || !value) return false;
    char text[32] = {};
    if (!UserSettingsGetNamed(name, text, sizeof(text))) return false;

    errno = 0;
    char* end = nullptr;
    const long parsed = std::strtol(text, &end, 0);
    if (errno == ERANGE || end == text || *end != '\\0' ||
        parsed < INT_MIN || parsed > INT_MAX) {
        return false;
    }
    *value = static_cast<int32>(parsed);
    return true;
}
