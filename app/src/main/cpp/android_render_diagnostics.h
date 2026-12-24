#pragma once

#include <atomic>
#include <cstdint>

namespace gtasan::android_render_diagnostics {

struct Snapshot {
    std::uint64_t game_frames;
    std::uint64_t frontend_frames;
    std::uint64_t gameplay_frames;
    std::uint64_t camera_begin_calls;
    std::uint64_t camera_begin_success;
    std::uint64_t camera_show_calls;
    std::uint64_t swap_calls;
    std::uint64_t swap_success;
    std::uint64_t swap_failures;
    std::uint64_t context_handoff_calls;
    std::uint64_t context_handoff_success;
    std::uint64_t context_handoff_failures;
    std::uint64_t game_frame_time_us;
    std::uint64_t camera_begin_failures;
    std::uint64_t camera_null_calls;
    std::uint64_t camera_raster_width;
    std::uint64_t camera_raster_height;
    std::uint64_t current_game_state;
    std::uint64_t presented_fps;
};

inline std::atomic<std::uint64_t> game_frames{0};
inline std::atomic<std::uint64_t> frontend_frames{0};
inline std::atomic<std::uint64_t> gameplay_frames{0};
inline std::atomic<std::uint64_t> camera_begin_calls{0};
inline std::atomic<std::uint64_t> camera_begin_success{0};
inline std::atomic<std::uint64_t> camera_show_calls{0};
inline std::atomic<std::uint64_t> swap_calls{0};
inline std::atomic<std::uint64_t> swap_success{0};
inline std::atomic<std::uint64_t> swap_failures{0};
inline std::atomic<std::uint64_t> context_handoff_calls{0};
inline std::atomic<std::uint64_t> context_handoff_success{0};
inline std::atomic<std::uint64_t> context_handoff_failures{0};
inline std::atomic<std::uint64_t> presented_fps{0};
inline std::atomic<std::uint64_t> game_frame_time_us{0};
inline std::atomic<std::uint64_t> camera_begin_failures{0};
inline std::atomic<std::uint64_t> camera_null_calls{0};
inline std::atomic<std::uint64_t> camera_raster_width{0};
inline std::atomic<std::uint64_t> camera_raster_height{0};
inline std::atomic<std::uint64_t> current_game_state{0};

inline Snapshot read() {
    return {
        game_frames.load(std::memory_order_relaxed),
        frontend_frames.load(std::memory_order_relaxed),
        gameplay_frames.load(std::memory_order_relaxed),
        camera_begin_calls.load(std::memory_order_relaxed),
        camera_begin_success.load(std::memory_order_relaxed),
        camera_show_calls.load(std::memory_order_relaxed),
        swap_calls.load(std::memory_order_relaxed),
        swap_success.load(std::memory_order_relaxed),
        swap_failures.load(std::memory_order_relaxed),
        context_handoff_calls.load(std::memory_order_relaxed),
        context_handoff_success.load(std::memory_order_relaxed),
        context_handoff_failures.load(std::memory_order_relaxed),
        game_frame_time_us.load(std::memory_order_relaxed),
        camera_begin_failures.load(std::memory_order_relaxed),
        camera_null_calls.load(std::memory_order_relaxed),
        camera_raster_width.load(std::memory_order_relaxed),
        camera_raster_height.load(std::memory_order_relaxed),
        current_game_state.load(std::memory_order_relaxed),
        presented_fps.load(std::memory_order_relaxed)
    };
}

inline void reset() {
    game_frames.store(0, std::memory_order_relaxed);
    frontend_frames.store(0, std::memory_order_relaxed);
    gameplay_frames.store(0, std::memory_order_relaxed);
    camera_begin_calls.store(0, std::memory_order_relaxed);
    camera_begin_success.store(0, std::memory_order_relaxed);
    camera_show_calls.store(0, std::memory_order_relaxed);
    swap_calls.store(0, std::memory_order_relaxed);
    swap_success.store(0, std::memory_order_relaxed);
    swap_failures.store(0, std::memory_order_relaxed);
    context_handoff_calls.store(0, std::memory_order_relaxed);
    context_handoff_success.store(0, std::memory_order_relaxed);
    context_handoff_failures.store(0, std::memory_order_relaxed);
    presented_fps.store(0, std::memory_order_relaxed);
    game_frame_time_us.store(0, std::memory_order_relaxed);
    camera_begin_failures.store(0, std::memory_order_relaxed);
    camera_null_calls.store(0, std::memory_order_relaxed);
    camera_raster_width.store(0, std::memory_order_relaxed);
    camera_raster_height.store(0, std::memory_order_relaxed);
    current_game_state.store(0, std::memory_order_relaxed);
}

} // namespace gtasan::android_render_diagnostics
