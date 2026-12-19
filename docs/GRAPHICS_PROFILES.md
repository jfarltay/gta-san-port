# Graphics profiles and performance settings

The launcher stores these profiles as preferences. They are configuration targets, not active renderer settings until the native engine adapter is implemented.

| Profile | Render scale default | Frame cap default | Shadows | Reflections | Effects | View distance |
|---|---:|---:|---|---|---|---|
| Very Low | 0.50× | 30 | Off | Off | Off | Short |
| Low | 0.75× | 45 | Off | Off | On | Low |
| Medium | 1.00× | 60 | On | Off | On | Medium |
| High | 1.25× | 60 | On | On | On | High |

## Resolution
Device native, 640×360, 854×480, 960×540, 1280×720, 1600×900, 1920×1080, 2560×1440 and 3840×2160.

## Render scale
0.50×, 0.60×, 0.70×, 0.75×, 0.85×, 0.90×, 1.00×, 1.10×, 1.25×, 1.50×, 1.75× and 2.00×.

## Frame caps
10, 15, 20, 24, 30, 40, 45, 50, 60, 72, 90, 120, 144, 165, 180, 240, 300, 360, 480, 600 and device maximum.

A cap is an upper target. It cannot override display refresh rate, GPU/CPU throughput, thermal limits, engine timing or frame pacing. Very high caps may increase heat and power use; benchmark before enabling them.

## Planned renderer-side optimizations
- Frame pacing and stable frame-time scheduling.
- Dynamic resolution with configurable lower and upper scale bounds.
- Texture streaming and bounded caches for 4–8 GB devices.
- Shader/pipeline cache to reduce repeat compilation stutter.
- Level-of-detail and view-distance budgets.
- Thermal-aware profile fallback and memory-pressure handling.
- Benchmark logging for average FPS, 1% lows, frame-time variance, RAM and temperature.

None of the planned renderer-side optimizations should be described as implemented until wired to the native engine and tested on physical devices.
