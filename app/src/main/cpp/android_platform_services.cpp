#include "android_platform_services.h"

#include <aaudio/AAudio.h>
#include <android/log.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <utility>

namespace gtasan::android_platform {
namespace {
constexpr const char* kTag = "GTASAN_Platform";
constexpr std::size_t kRingFrames = 16384;
struct AudioState {
    std::array<float, kRingFrames * 2> samples{};
    std::atomic<std::uint64_t> read_frame{0};
    std::atomic<std::uint64_t> write_frame{0};
    AAudioStream* stream = nullptr;
    int channels = 2;
    std::mutex mutex;
} audio;
std::mutex paths_mutex;
std::string files_dir;
std::string cache_dir;
std::atomic<bool> initialized{false};

bool make_dirs(const std::string& path) {
    if (path.empty()) return false;
    std::string current;
    current.reserve(path.size());
    for (std::size_t i = 0; i < path.size(); ++i) {
        current.push_back(path[i]);
        if (path[i] == '/' && current.size() > 1) {
            if (mkdir(current.c_str(), 0700) != 0 && access(current.c_str(), F_OK) != 0) return false;
        }
    }
    if (mkdir(current.c_str(), 0700) != 0 && access(current.c_str(), F_OK) != 0) return false;
    struct stat st{};
    return stat(current.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

aaudio_data_callback_result_t audio_callback(
        AAudioStream*, void* user_data, void* audio_data, int32_t num_frames) {
    auto* state = static_cast<AudioState*>(user_data);
    auto* output = static_cast<float*>(audio_data);
    const std::uint64_t read = state->read_frame.load(std::memory_order_relaxed);
    const std::uint64_t write = state->write_frame.load(std::memory_order_acquire);
    const std::uint64_t available = write > read ? write - read : 0;
    const std::size_t frames = static_cast<std::size_t>(
        std::min<std::uint64_t>(available, static_cast<std::uint64_t>(num_frames)));
    for (std::size_t i = 0; i < frames; ++i) {
        const std::size_t slot = static_cast<std::size_t>((read + i) % kRingFrames);
        output[i * state->channels] = state->samples[slot * 2];
        if (state->channels == 2) output[i * 2 + 1] = state->samples[slot * 2 + 1];
    }
    const std::size_t total = static_cast<std::size_t>(num_frames) * state->channels;
    std::fill(output + frames * state->channels, output + total, 0.0f);
    state->read_frame.store(read + frames, std::memory_order_release);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
}

bool initialize(const std::string& files, const std::string& cache) {
    if (files.empty() || cache.empty() || files.size() > 4096 || cache.size() > 4096) return false;
    if (!make_dirs(files) || !make_dirs(cache)) return false;
    std::lock_guard<std::mutex> lock(paths_mutex);
    files_dir = files;
    cache_dir = cache;
    initialized.store(true, std::memory_order_release);
    log_info(kTag, "Android platform services initialized");
    return true;
}
void shutdown() {
    stop_audio();
    initialized.store(false, std::memory_order_release);
    std::lock_guard<std::mutex> lock(paths_mutex);
    files_dir.clear();
    cache_dir.clear();
}
bool ready() { return initialized.load(std::memory_order_acquire); }
std::string files_directory() { std::lock_guard<std::mutex> lock(paths_mutex); return files_dir; }
std::string cache_directory() { std::lock_guard<std::mutex> lock(paths_mutex); return cache_dir; }
std::string game_data_directory() { return path_in_files("game-data"); }
std::string path_in_files(const std::string& relative) {
    if (relative.empty() || relative.front() == '/' || relative.find("..") != std::string::npos) return {};
    const auto root = files_directory();
    return root.empty() ? std::string{} : root + "/" + relative;
}
bool ensure_directory(const std::string& path) { return make_dirs(path); }
bool file_exists(const std::string& path) {
    struct stat st{};
    return !path.empty() && stat(path.c_str(), &st) == 0;
}
double monotonic_seconds() {
    timespec ts{};
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0.0;
    return static_cast<double>(ts.tv_sec) + static_cast<double>(ts.tv_nsec) / 1.0e9;
}
void log_info(const char* tag, const char* message) {
    __android_log_write(ANDROID_LOG_INFO, tag ? tag : kTag, message ? message : "");
}
void log_error(const char* tag, const char* message) {
    __android_log_write(ANDROID_LOG_ERROR, tag ? tag : kTag, message ? message : "");
}
bool start_audio(int sample_rate, int channels) {
    if (sample_rate < 8000 || sample_rate > 192000 || (channels != 1 && channels != 2)) return false;
    std::lock_guard<std::mutex> lock(audio.mutex);
    if (audio.stream) return true;
    audio.channels = channels;
    audio.read_frame.store(0);
    audio.write_frame.store(0);
    AAudioStreamBuilder* builder = nullptr;
    if (AAudio_createStreamBuilder(&builder) != AAUDIO_OK || !builder) return false;
    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setChannelCount(builder, channels);
    AAudioStreamBuilder_setSampleRate(builder, sample_rate);
    AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setDataCallback(builder, audio_callback, &audio);
    const aaudio_result_t opened = AAudioStreamBuilder_openStream(builder, &audio.stream);
    AAudioStreamBuilder_delete(builder);
    if (opened != AAUDIO_OK || !audio.stream) { audio.stream = nullptr; return false; }
    if (AAudioStream_requestStart(audio.stream) != AAUDIO_OK) {
        AAudioStream_close(audio.stream);
        audio.stream = nullptr;
        return false;
    }
    return true;
}
void stop_audio() {
    std::lock_guard<std::mutex> lock(audio.mutex);
    if (!audio.stream) return;
    AAudioStream_requestStop(audio.stream);
    AAudioStream_close(audio.stream);
    audio.stream = nullptr;
    audio.read_frame.store(0);
    audio.write_frame.store(0);
}
std::size_t write_audio(const float* samples, std::size_t frames) {
    if (!samples || frames == 0 || !audio.stream) return 0;
    const std::uint64_t write = audio.write_frame.load(std::memory_order_relaxed);
    const std::uint64_t read = audio.read_frame.load(std::memory_order_acquire);
    const std::size_t free_frames = kRingFrames - static_cast<std::size_t>(
        std::min<std::uint64_t>(write - read, kRingFrames));
    const std::size_t accepted = std::min(frames, free_frames);
    for (std::size_t i = 0; i < accepted; ++i) {
        const std::size_t slot = static_cast<std::size_t>((write + i) % kRingFrames);
        audio.samples[slot * 2] = samples[i * audio.channels];
        audio.samples[slot * 2 + 1] = audio.channels == 2 ? samples[i * 2 + 1] : samples[i];
    }
    audio.write_frame.store(write + accepted, std::memory_order_release);
    return accepted;
}
}
