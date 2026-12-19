# Full-screen rendering and internal resolution

## Requirement
Changing graphics quality must never shrink the game image or reveal Android navigation/status bars. The game presentation remains edge-to-edge across the complete physical display.

## Correct renderer design
- Keep the Android window and EGL/Vulkan presentation surface at the physical display size.
- Allocate an internal render target using the selected resolution or render scale.
- Render the 3D scene into that smaller/larger internal target.
- Upscale or downscale the completed frame into the full-size presentation surface.
- Preserve the selected aspect-ratio policy (default: fit the full display without changing the physical surface; use letterboxing only if the user explicitly selects it).
- Re-apply immersive sticky mode after window focus changes and after surface recreation.

Thus Very Low can render internally at a lower resolution but still present a full-screen image. It must not change Android display resolution or resize the Activity window.

## Current implementation status
The Android Activity already requests immersive fullscreen and hides navigation/status bars. The native bootstrap is not a game renderer yet, so it cannot draw or scale GTA frames. The above surface/render-target separation is the required design for the real engine integration; do not claim it is active until the renderer implements it and is tested on device.
