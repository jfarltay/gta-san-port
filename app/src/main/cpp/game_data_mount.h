#pragma once
#include <string>
namespace gtasan::game_data_mount {
bool mount(const std::string& path);
void unmount();
bool is_mounted();
std::string root();
const char* status();
}
