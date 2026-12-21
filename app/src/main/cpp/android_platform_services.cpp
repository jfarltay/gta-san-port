// Android implementations for platform services whose behavior is independent
// of a desktop window system. Window/device/filesystem initialization is kept
// out of this file until its Android implementation is complete.
#include <rwcore.h>
#include <rwplcore.h>

#include "RwStuff/MemoryMgr.h"
#include "skeleton/platform.h"

#include <cstring>
#include <time.h>

namespace {

RwMemoryFunctions androidMemoryFunctions = {
    CMemoryMgr::Malloc,
    CMemoryMgr::Free,
    CMemoryMgr::Realloc,
    CMemoryMgr::Calloc,
};

}  // namespace

RwUInt32 psTimer() {
    timespec now{};
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        return 0;
    }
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
    return '\\\\';
}

RwChar *psPathnameCreate(const RwChar *source) {
    if (source == nullptr) {
        return nullptr;
    }

    const size_t length = std::strlen(source);
    RwChar *copy = static_cast<RwChar *>(CMemoryMgr::Malloc(length + 1, 0));
    if (copy == nullptr) {
        return nullptr;
    }

    std::memcpy(copy, source, length + 1);
    for (size_t i = 0; i < length; ++i) {
        if (copy[i] == '/') {
            copy[i] = '\\\\';
        }
    }
    return copy;
}

void psPathnameDestroy(RwChar *buffer) {
    if (buffer != nullptr) {
        RwFree(buffer);
    }
}

void psTerminate() {
    // Android-owned resources are released by the host lifecycle and renderer.
}
