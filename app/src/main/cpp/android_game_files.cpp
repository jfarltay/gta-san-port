#include "android_game_files.h"
#include "game_data_mount.h"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <utility>
#include <dirent.h>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace gtasan::android_game_files {
namespace {
bool safe_relative(const std::string& path) {
    if (path.empty() || path.size() > 4096 || path.front() == '/' ||
        path.find(char{0}) != std::string::npos || path.find(':') != std::string::npos)
        return false;
    std::size_t start = 0;
    while (start <= path.size()) {
        const auto end = path.find('/', start);
        const auto part = path.substr(start, end == std::string::npos ? end : end - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return true;
}
bool inside_root(const std::string& root, const std::string& candidate) {
    if (root.empty() || candidate.size() <= root.size()) return false;
    return candidate.compare(0, root.size(), root) == 0 &&
           (root.back() == '/' || candidate[root.size()] == '/');
}
}

bool resolve(const std::string& relative_path, std::string* absolute_path) {
    if (!absolute_path || !safe_relative(relative_path)) return false;
    const std::string base = game_data_mount::root();
    if (base.empty()) return false;
    const std::string joined = base + "/" + relative_path;
    char canonical[4096];
    if (!realpath(joined.c_str(), canonical)) return false;
    const std::string resolved(canonical);
    if (!inside_root(base, resolved)) return false;
    *absolute_path = resolved;
    return true;
}

bool exists(const std::string& relative_path) {
    std::string path;
    struct stat info{};
    return resolve(relative_path, &path) && stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

std::int64_t size(const std::string& relative_path) {
    std::string path;
    struct stat info{};
    if (!resolve(relative_path, &path) || stat(path.c_str(), &info) != 0 ||
        !S_ISREG(info.st_mode) || info.st_size < 0) return -1;
    return static_cast<std::int64_t>(info.st_size);
}

int open_read(const std::string& relative_path) {
    std::string path;
    if (!resolve(relative_path, &path)) return -1;
    struct stat info{};
    if (stat(path.c_str(), &info) != 0 || !S_ISREG(info.st_mode)) return -1;
    return open(path.c_str(), O_RDONLY | O_CLOEXEC);
}

bool list_directory(const std::string& relative_path, std::vector<std::string>* entries) {
    if (!entries) return false;
    std::string path;
    if (!resolve(relative_path, &path)) return false;
    DIR* directory = opendir(path.c_str());
    if (!directory) return false;
    std::vector<std::string> found;
    errno = 0;
    while (dirent* item = readdir(directory)) {
        const std::string name(item->d_name);
        if (name != "." && name != "..") found.push_back(name);
    }
    const bool ok = errno == 0;
    closedir(directory);
    if (!ok) return false;
    std::sort(found.begin(), found.end());
    *entries = std::move(found);
    return true;
}
}
