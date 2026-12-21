#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace gtasan::android_platform {
bool initialize(const std::string& files_dir, const std::string& cache_dir);
void shutdown();
bool ready();
std::string files_directory();
std::string cache_directory();
std::string game_data_directory();
std::string path_in_files(const std::string& relative);
bool ensure_directory(const std::string& path);
bool file_exists(const std::string& path);
double monotonic_seconds();
void log_info(const char* tag, const char* message);
void log_error(const char* tag, const char* message);

// Android AAudio PCM output. Samples are interleaved float PCM.
// write_audio() is non-blocking and returns the number of frames queued.
bool start_audio(int sample_rate = 48000, int channels = 2);
void stop_audio();
std::size_t write_audio(const float* samples, std::size_t frames);
}
