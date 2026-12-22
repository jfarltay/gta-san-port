#include "precompiled.h"
#include <windows.h>
#include "platform.h"
#include "skeleton/platform.h"
#include "sa_modern_android_compat.h"
#include "win/osw.h"
#include "win/win.h"
#include "pads.h"

#include <cstring>

// Keep Android's input/focus compatibility symbols in a dedicated translation
// unit. This prevents platform declarations and the large platform bootstrap
// unit from acquiring inconsistent declarations or macro state.
#ifndef GTASAN_ANDROID_DIMOUSESTATE2_DEFINED
#define GTASAN_ANDROID_DIMOUSESTATE2_DEFINED
struct _DIMOUSESTATE2 {
    LONG lX;
    LONG lY;
    LONG lZ;
    BYTE rgbButtons[8];
};
#endif

CJoySticks AllValidWinJoys;

CJoySticks::CJoySticks() {
    ClearJoyInfo(0);
    ClearJoyInfo(1);
}

void CJoySticks::ClearJoyInfo(int index) {
    if (index < 0 || index >= 2) return;
    std::memset(&JoyStickNum[index], 0, sizeof(JoyStickNum[index]));
}

int PortPadFamily(int) { return PORT_PAD_FAMILY_NONE; }
int PortPadButtonOf(int, int) { return PORT_PAD_BUTTON_NONE; }
bool PortPadGetState(int, PortPadState* state) {
    if (state) std::memset(state, 0, sizeof(*state));
    return false;
}
bool PortPadsActive() { return false; }

long DInput_InitMouseDevice(bool) { return E_FAIL; }
long DInput8_GetMouseState(struct _DIMOUSESTATE2* state) {
    if (state) std::memset(state, 0, sizeof(*state));
    return E_FAIL;
}
void DIReleaseMouse() {}

bool IsForeground() { return true; }
bool isForegroundWindow() { return true; }

int CapturePad(unsigned int) { return 0; }
char* getDvdGamePath() { return nullptr; }

extern "C" void gtaTranslateShiftKey(RsKeyCodes* key, int down) {
    (void)down;
    if (!key) return;
    *key = PortWindowIsShiftDown(false) ? rsLSHIFT : rsNULL;
    if (*key != rsNULL) return;
    *key = PortWindowIsShiftDown(true) ? rsRSHIFT : rsNULL;
}
