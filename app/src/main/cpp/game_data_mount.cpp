#include "game_data_mount.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <mutex>
#include <string>
#include <system_error>

namespace gtasan::game_data_mount {
namespace {
namespace fs = std::filesystem;
std::mutex mutex;
std::string mounted_root;
std::string last_error = "not-mounted";
bool mounted = false;

bool regular_file(const fs::path& path) {
    std::error_code ec;
    return fs::is_regular_file(path, ec) && !ec;
}

fs::path find_case_insensitive_entry(const fs::path& directory_path, const char* expected_name, bool want_directory) {
    std::error_code ec;
    if (!fs::is_directory(directory_path, ec) || ec) return {};
    const std::string expected(expected_name);
    for (fs::directory_iterator it(directory_path, fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end; it.increment(ec)) {
        const auto name = it->path().filename().string();
        if (name.size() != expected.size() ||
            !std::equal(name.begin(), name.end(), expected.begin(),
                [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); })) {
            continue;
        }
        ec.clear();
        const bool matches = want_directory ? fs::is_directory(it->path(), ec)
                                            : fs::is_regular_file(it->path(), ec);
        if (!ec && matches) return it->path();
        ec.clear();
    }
    return {};
}

fs::path resolve_case_insensitive(const fs::path& base, std::initializer_list<const char*> parts,
                                  bool final_is_directory = false) {
    fs::path current = base;
    std::size_t index = 0;
    const std::size_t count = parts.size();
    for (const char* part : parts) {
        ++index;
        current = find_case_insensitive_entry(current, part,
            index < count || final_is_directory);
        if (current.empty()) return {};
    }
    return current;
}

bool has_pc_version_marker(const fs::path& path) {
    // sa_modern ValidateVersion decodes one byte per 100-byte record, starting at offset 100.
    // Validate the same fixed prefix here so malformed data cannot reach its upstream infinite wait.
    static constexpr char expected[] = "grandtheftauto3";
    std::ifstream input(path, std::ios::binary);
    if (!input) return false;
    for (std::size_t i = 0; i < sizeof(expected) - 1; ++i) {
        input.seekg(static_cast<std::streamoff>(100 + i * 100), std::ios::beg);
        unsigned char encoded = 0;
        if (!input.read(reinterpret_cast<char*>(&encoded), 1)) return false;
        const unsigned char decoded = static_cast<unsigned char>(encoded - 23u);
        if (decoded != static_cast<unsigned char>(expected[i])) return false;
    }
    return true;
}

bool directory(const fs::path& path) {
    std::error_code ec;
    return fs::is_directory(path, ec) && !ec;
}

bool is_game_root(const fs::path& candidate, std::string& reason) {
    // Windows game archives commonly use Data/Models/Audio and GTA_SA.EXE.
    // Android paths are case-sensitive, so resolve every required component
    // using the same case-insensitive rules as the Kotlin import validator.
    if (find_case_insensitive_entry(candidate, "gta_sa.exe", false).empty()) {
        reason = "missing gta_sa.exe";
        return false;
    }
    const fs::path data_dir = resolve_case_insensitive(candidate, {"data"}, true);
    if (data_dir.empty()) {
        reason = "missing data/";
        return false;
    }
    if (resolve_case_insensitive(candidate, {"data", "gta.dat"}).empty()) {
        reason = "missing data/gta.dat";
        return false;
    }
    const fs::path models_dir = resolve_case_insensitive(candidate, {"models"}, true);
    if (models_dir.empty()) {
        reason = "missing models/";
        return false;
    }
    if (resolve_case_insensitive(candidate, {"models", "gta3.img"}).empty()) {
        reason = "missing models/gta3.img";
        return false;
    }
    // sa_modern's ValidateVersion reads this exact file before the Game Core starts.
    const fs::path version_file =
        resolve_case_insensitive(candidate, {"models", "coll", "peds.col"});
    if (version_file.empty()) {
        reason = "missing models/coll/peds.col";
        return false;
    }
    if (!has_pc_version_marker(version_file)) {
        reason = "models/coll/peds.col is not a compatible GTA SA PC version";
        return false;
    }
    if (resolve_case_insensitive(candidate, {"audio"}, true).empty()) {
        reason = "missing audio/";
        return false;
    }
    reason.clear();
    return true;
}

bool locate_game_root(const fs::path& selected, fs::path& result, std::string& reason) {
    if (!directory(selected)) {
        reason = "selected path is not a directory";
        return false;
    }

    if (is_game_root(selected, reason)) {
        result = selected;
        return true;
    }

    // Importers may place the original game folder one level (or several levels)
    // below app-private game-data/. Bound traversal to avoid pathological trees.
    std::error_code ec;
    fs::recursive_directory_iterator it(
        selected, fs::directory_options::skip_permission_denied, ec), end;
    if (ec) {
        reason = "cannot scan selected directory";
        return false;
    }
    for (; it != end; it.increment(ec)) {
        if (ec) {
            ec.clear();
            continue;
        }
        if (!it->is_directory(ec) || ec) {
            ec.clear();
            continue;
        }
        if (it.depth() > 8) {
            it.disable_recursion_pending();
            continue;
        }
        std::string candidate_reason;
        if (is_game_root(it->path(), candidate_reason)) {
            result = it->path();
            reason.clear();
            return true;
        }
    }
    return false;
}
}  // namespace

bool validate(const std::string& path, std::string* error) {
    if (path.empty() || path.size() > 4096) {
        if (error) *error = "invalid selected path";
        return false;
    }
    std::error_code ec;
    const fs::path selected = fs::canonical(fs::path(path), ec);
    if (ec) {
        if (error) *error = "selected path does not exist";
        return false;
    }
    fs::path game_root;
    std::string reason;
    const bool ok = locate_game_root(selected, game_root, reason);
    if (!ok && error) *error = reason.empty() ? "compatible PC game data not found" : reason;
    return ok;
}

bool mount(const std::string& path) {
    if (path.empty() || path.size() > 4096) {
        std::lock_guard<std::mutex> lock(mutex);
        last_error = "invalid selected path";
        return false;
    }
    std::error_code ec;
    const fs::path selected = fs::canonical(fs::path(path), ec);
    if (ec) {
        std::lock_guard<std::mutex> lock(mutex);
        last_error = "selected path does not exist";
        return false;
    }

    fs::path game_root;
    std::string reason;
    if (!locate_game_root(selected, game_root, reason)) {
        std::lock_guard<std::mutex> lock(mutex);
        mounted_root.clear();
        mounted = false;
        last_error = reason.empty() ? "compatible PC game data not found" : reason;
        return false;
    }

    const std::string resolved = game_root.string();
    std::lock_guard<std::mutex> lock(mutex);
    mounted_root = resolved;
    mounted = true;
    last_error.clear();
    return true;
}

void unmount() {
    std::lock_guard<std::mutex> lock(mutex);
    mounted_root.clear();
    mounted = false;
    last_error = "not-mounted";
}

bool is_mounted() {
    std::lock_guard<std::mutex> lock(mutex);
    return mounted;
}

std::string root() {
    std::lock_guard<std::mutex> lock(mutex);
    return mounted_root;
}

std::string error() {
    std::lock_guard<std::mutex> lock(mutex);
    return last_error;
}

const char* status() {
    std::lock_guard<std::mutex> lock(mutex);
    return mounted ? "validated-and-mounted" : "not-mounted";
}
}  // namespace gtasan::game_data_mount
