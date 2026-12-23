#pragma once
#include <string>

namespace gtasan::game_data_mount {
bool validate(const std::string& path, std::string* error = nullptr);
bool mount(const std::string& path);
void unmount();
bool is_mounted();
std::string root();
std::string error();
const char* status();
}  // namespace gtasan::game_data_mount
