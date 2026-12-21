#include "engine_graphics_config.h"
#include <atomic>
#include <algorithm>
namespace gtasan::engine_graphics_config {
namespace {
std::atomic<int> w{0}, h{0}, fps{60}, textures{1}, distance{2}, aa{0}, memory{256};
std::atomic<float> scale{1.0f};
std::atomic<bool> shadow{false}, reflect{false}, effects{true}, streaming{true}, adaptive{true};
}
Settings defaults() { return {0,0,60,1.0f,false,false,1,2,0,256,true,true,true}; }
Settings sanitize(Settings s) {
    s.width = std::clamp(s.width, 0, 3840);
    s.height = std::clamp(s.height, 0, 2160);
    s.fps_cap = std::clamp(s.fps_cap, 15, 120);
    if (!(s.render_scale >= 0.5f && s.render_scale <= 2.0f)) s.render_scale = 1.0f;
    s.texture_quality = std::clamp(s.texture_quality, 0, 3);
    s.view_distance = std::clamp(s.view_distance, 0, 4);
    s.anti_aliasing = std::clamp(s.anti_aliasing, 0, 4);
    s.memory_budget_mb = std::clamp(s.memory_budget_mb, 64, 2048);
    return s;
}
void set(Settings s) {
    s = sanitize(s);
    w.store(s.width); h.store(s.height); fps.store(s.fps_cap); scale.store(s.render_scale);
    shadow.store(s.shadows); reflect.store(s.reflections); textures.store(s.texture_quality);
    distance.store(s.view_distance); aa.store(s.anti_aliasing); memory.store(s.memory_budget_mb);
    effects.store(s.post_processing); streaming.store(s.texture_streaming); adaptive.store(s.adaptive_memory);
}
Settings get() {
    return {w.load(),h.load(),fps.load(),scale.load(),shadow.load(),reflect.load(),
        textures.load(),distance.load(),aa.load(),memory.load(),effects.load(),streaming.load(),adaptive.load()};
}
}
