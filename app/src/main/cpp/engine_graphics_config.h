#pragma once
namespace gtasan::engine_graphics_config {
struct Settings { int width; int height; int fps_cap; float render_scale; bool shadows; bool reflections; };
Settings defaults();
Settings sanitize(Settings value);
void set(Settings value);
Settings get();
}
