#pragma once
namespace gtasan::engine_graphics_config {
struct Settings {
    int width;
    int height;
    int fps_cap;
    float render_scale;
    bool shadows;
    bool reflections;
    int texture_quality;
    int view_distance;
    int anti_aliasing;
    int memory_budget_mb;
    bool post_processing;
    bool texture_streaming;
    bool adaptive_memory;
};
Settings defaults();
Settings sanitize(Settings value);
void set(Settings value);
Settings get();
}
