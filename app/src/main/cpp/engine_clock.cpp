#include "engine_clock.h"
#include <algorithm>
#include <cmath>
namespace gtasan::engine_clock {
namespace { constexpr double kTick=1.0/30.0; constexpr double kMaxFrame=0.25; double accumulator=0.0; }
void reset(){ accumulator=0.0; }
Step advance(float elapsed) {
    if (!std::isfinite(elapsed) || elapsed < 0.0f) elapsed=0.0f;
    const double frame=std::min<double>(elapsed,kMaxFrame);
    accumulator=std::min(accumulator+frame,kTick*8.0);
    const int ticks=static_cast<int>(accumulator/kTick);
    accumulator-=ticks*kTick;
    return {static_cast<float>(frame),static_cast<float>(accumulator/kTick),ticks};
}
}
