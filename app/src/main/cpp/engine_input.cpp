#include "engine_input.h"
#include <atomic>
#include <algorithm>
#include <cmath>
namespace gtasan::engine_input {
namespace { std::atomic<float> x{0}, y{0}; std::atomic<unsigned int> mask{0}; std::atomic<unsigned long long> seq{0}; }
void update(float nx, float ny, int buttons) {
    x.store(std::isfinite(nx) ? std::clamp(nx,-1.0f,1.0f) : 0.0f);
    y.store(std::isfinite(ny) ? std::clamp(ny,-1.0f,1.0f) : 0.0f);
    mask.store(static_cast<unsigned int>(buttons) & 0x7fffffffU);
    seq.fetch_add(1);
}
Snapshot read() { return {x.load(),y.load(),mask.load(),seq.load()}; }
void reset() { update(0,0,0); }
}
