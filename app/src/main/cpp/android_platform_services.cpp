// Android implementations for the platform services shared by the upstream game core.
#include <rwcore.h>
#include <rwplcore.h>

#include "Core/FileMgr.h"
#include "game_data_mount.h"
#include "RwStuff/MemoryMgr.h"
#include "skeleton/platform.h"
#include "skeleton/skeleton.h"
#include "win/win.h"

#include <android/log.h>
#include <cstdlib>
#include <cstring>
#include <time.h>
#include <unistd.h>
#include <string>

namespace {
constexpr const char* kTag = "GTASAN_Platform";

RwMemoryFunctions androidMemoryFunctions = {
    CMemoryMgr::Malloc,
    CMemoryMgr::Free,
    CMemoryMgr::Realloc,
    CMemoryMgr::Calloc,
};

}  // namespace

// The original platform layer owns this storage and exposes it through RsGlobal.ps.
psGlobalType PsGlobal{};

RwBool psInitialize() {
    std::memset(&PsGlobal, 0, sizeof(PsGlobal));
    RsGlobal.ps = &PsGlobal;
    // CFileMgr stores the process working directory as its game root. Point it
    // at the validated Android game-data mount before initializing its paths.
    const std::string root = gtasan::game_data_mount::root();
    if (root.empty() || chdir(root.c_str()) != 0) {
        __android_log_print(ANDROID_LOG_ERROR, kTag,
                            "Game data mount is missing or cannot become current directory");
        return FALSE;
    }
    CFileMgr::Initialise();
    __android_log_print(ANDROID_LOG_INFO, kTag,
                        "Android platform core initialized at %s", root.c_str());
    return TRUE;
}

RwBool psInstallFileSystem() {
    // Re-assert the mounted root when RenderWare installs its file interface.
    // CFileMgr's upstream fopen/chdir implementation resolves game-relative
    // paths from this directory.
    const std::string root = gtasan::game_data_mount::root();
    if (root.empty() || chdir(root.c_str()) != 0) {
        __android_log_print(ANDROID_LOG_ERROR, kTag,
                            "Unable to install Android game-data filesystem");
        return FALSE;
    }
    return TRUE;
}

RwUInt32 psTimer() {
    timespec now{};
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return 0;
    const unsigned long long milliseconds =
        static_cast<unsigned long long>(now.tv_sec) * 1000ULL +
        static_cast<unsigned long long>(now.tv_nsec) / 1000000ULL;
    return static_cast<RwUInt32>(milliseconds & 0xffffffffULL);
}

RwMemoryFunctions *psGetMemoryFunctions() {
    return &androidMemoryFunctions;
}

RwChar psPathGetSeparator() {
    // Game assets and the upstream CFileMgr use Windows-style separators.
    return '\\';
}

RwChar *psPathnameCreate(const RwChar *source) {
    if (source == nullptr) return nullptr;
    const size_t length = std::strlen(source);
    RwChar *copy = static_cast<RwChar *>(CMemoryMgr::Malloc(length + 1, 0));
    if (copy == nullptr) return nullptr;
    std::memcpy(copy, source, length + 1);
    for (size_t i = 0; i < length; ++i)
        if (copy[i] == '/') copy[i] = '\\';
    return copy;
}

void psPathnameDestroy(RwChar *buffer) {
    if (buffer != nullptr) RwFree(buffer);
}

RwBool psNativeTextureSupport() {
    // Do not advertise DXT/native texture support until the Android GLES
    // RenderWare driver reports the formats it can actually upload.
    return FALSE;
}

void psErrorMessage(const RwChar *message) {
    __android_log_print(ANDROID_LOG_ERROR, kTag, "%s", message ? message : "(null)");
}

void psWarningMessage(const RwChar *message) {
    __android_log_print(ANDROID_LOG_WARN, kTag, "%s", message ? message : "(null)");
}

void psFatalErrorMessage(const RwChar *message) {
    __android_log_print(ANDROID_LOG_FATAL, kTag, "Fatal game platform error: %s",
                        message ? message : "(null)");
    std::abort();
}

void psTerminate() {
    // CFileMgr and game-owned resources are shut down by CGame's lifecycle.
}
