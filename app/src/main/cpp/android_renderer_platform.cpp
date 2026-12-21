// Android-owned support for the pinned upstream GLES2 renderer's platform ABI.
// The app owns the data/cache directories, EGL surface and lifecycle.
#include <sys/stat.h>
#include <cstdlib>
#include <string>

bool portRateTrace = false;
unsigned long long portRateQueueWait = 0;
unsigned portRateQueueFlushes = 0;
unsigned portRateQueueFinishes = 0;

void PortWaitNote(const char*, const void*) {}

bool PortTakeScreenshotRequest(char*, unsigned) { return false; }

const char* PortStartDirectory()
{
    const char* value = std::getenv("GTASA_START_DIR");
    return value && *value ? value : "/data/user/0/com.matrix.gtasan/files";
}

const char* PortCacheDirectory()
{
    static std::string path;
    if (path.empty()) {
        const char* configured = std::getenv("GTASA_CACHE_DIR");
        path = configured && *configured
            ? configured
            : "/data/user/0/com.matrix.gtasan/cache/gtasan";
        mkdir("/data/user/0/com.matrix.gtasan/cache", 0700);
        mkdir(path.c_str(), 0700);
    }
    return path.c_str();
}
