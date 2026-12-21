#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace gtasan::android_game_files {
// Resolve an existing path beneath the mounted, user-supplied game-data root.
// Absolute paths, traversal, and symlinks escaping the root are rejected.
bool resolve(const std::string& relative_path, std::string* absolute_path);
bool exists(const std::string& relative_path);
std::int64_t size(const std::string& relative_path);
int open_read(const std::string& relative_path);
bool list_directory(const std::string& relative_path, std::vector<std::string>* entries);
}
