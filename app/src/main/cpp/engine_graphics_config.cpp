#include "engine_graphics_config.h"
#include <atomic>
#include <algorithm>
namespace gtasan::engine_graphics_config {
namespace { std::atomic<int> w{0},h{0},fps{60}; std::atomic<float> scale{1.0f}; std::atomic<bool> shadow{false},reflect{false}; }
Settings defaults(){ return {0,0,60,1.0f,false,false}; }
Settings sanitize(Settings s){
 s.width=std::clamp(s.width,0,3840); s.height=std::clamp(s.height,0,2160);
 s.fps_cap=std::clamp(s.fps_cap,15,120);
 if (!(s.render_scale>=0.5f && s.render_scale<=1.5f)) s.render_scale=1.0f;
 return s;
}
void set(Settings s){ s=sanitize(s); w.store(s.width); h.store(s.height); fps.store(s.fps_cap); scale.store(s.render_scale); shadow.store(s.shadows); reflect.store(s.reflections); }
Settings get(){ return {w.load(),h.load(),fps.load(),scale.load(),shadow.load(),reflect.load()}; }
}
