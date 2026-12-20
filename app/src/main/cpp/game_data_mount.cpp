#include "game_data_mount.h"
#include <sys/stat.h>
#include <mutex>
#include <string>
#include <cstdlib>

namespace gtasan::game_data_mount {
namespace { std::mutex mutex; std::string mounted_root; bool mounted=false; }
bool mount(const std::string& path) {
    if (path.empty() || path.size() > 4096) return false;
    char resolved[4096];
    if (!realpath(path.c_str(), resolved)) return false;
    struct stat info{};
    if (stat(resolved, &info) != 0 || !S_ISDIR(info.st_mode)) return false;
    std::lock_guard<std::mutex> lock(mutex);
    mounted_root = resolved;
    mounted = true;
    return true;
}
void unmount() {
    std::lock_guard<std::mutex> lock(mutex);
    mounted_root.clear();
    mounted = false;
}
bool is_mounted() { std::lock_guard<std::mutex> lock(mutex); return mounted; }
std::string root() { std::lock_guard<std::mutex> lock(mutex); return mounted_root; }
const char* status() { return is_mounted() ? "mounted" : "not-mounted"; }
}
