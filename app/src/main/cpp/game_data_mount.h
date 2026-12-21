#pragma once
#include <string>
#include <vector>

namespace gtasan::game_data_mount {
bool mount(const std::string& path);
void unmount();
bool is_mounted();
std::string root();
const char* status();

// Checks the minimum user-supplied GTA SA data layout without copying,
// downloading, or distributing any proprietary game files.
bool validate_required_layout(std::vector<std::string>* missing = nullptr);
}
