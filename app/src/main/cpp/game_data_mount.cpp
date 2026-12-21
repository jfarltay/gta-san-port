#include "game_data_mount.h"
#include "android_game_files.h"
#include <cstdlib>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace gtasan::game_data_mount {
namespace {
std::mutex mutex;
std::string mounted_root;
bool mounted = false;

bool regular_file(const std::string& path) {
    struct stat info{};
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}
}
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

bool validate_required_layout(std::vector<std::string>* missing) {
    const std::string base = root();
    if (base.empty()) {
        if (missing) *missing = {"data/gta.dat", "models/gta3.img"};
        return false;
    }
    const std::vector<std::string> required = {"data/gta.dat", "models/gta3.img"};
    std::vector<std::string> absent;
    for (const auto& relative : required)
        if (!android_game_files::exists(relative)) absent.push_back(relative);
    if (missing) *missing = absent;
    return absent.empty();
}
}
