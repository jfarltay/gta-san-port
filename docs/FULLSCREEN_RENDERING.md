# Internal render resolution and fullscreen presentation

## Required behavior
The Android app window and final presentation surface stay at the physical display size in every graphics preset. Lowering internal resolution must never resize the Activity or reveal system bars.

## Internal resolution options
426×240, 512×288, 640×360, 854×480, 960×540, 1280×720, 1600×900, 1920×1080, 2560×1440, 3840×2160 and device native.

## Rendering pipeline to implement
1. Create the EGL/Vulkan swapchain or Android presentation surface at the full physical display dimensions.
2. Allocate an off-screen color/depth render target at the chosen internal resolution (or render scale).
3. Render the game scene into that off-screen target.
4. Upscale the completed frame to the full-size presentation surface using a suitable filter.
5. Keep the full-screen immersive window and reapply immersive sticky mode after focus changes and surface recreation.

Do not call Android display-size APIs to change the phone's actual resolution. The quality setting controls only the internal render target.

## Aspect ratio
The final output fills the physical screen. If source and display aspect ratios differ, use a configurable policy. Default should be full-screen stretch only if the user explicitly accepts distortion; otherwise crop minimally or letterbox. The project requirement is no black bars, so implement a tested full-screen fit policy and document any small crop needed to preserve proportions.

## Status
The launcher now exposes additional low internal resolution choices and retains immersive fullscreen. The current JNI library is only a bootstrap probe: no render target, upscaler, EGL/Vulkan renderer or GTA engine has been integrated yet. Therefore this document defines the renderer contract, not a claim of completed in-game scaling.
