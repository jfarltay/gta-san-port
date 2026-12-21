package com.matrix.gtasan

import android.view.Surface

/**
 * JNI boundary for the Android ARM64 runtime bootstrap.
 * Surface and touch telemetry are forwarded here; this is not the GTA game engine.
 */
object NativeEngine {
    init { System.loadLibrary("gtasan_native") }

    external fun getStatus(): String
    /** Latest normalized input frame consumed by the Android runtime adapter. */
    external fun getGameInputSnapshot(): FloatArray
    external fun onSurfaceChanged(width: Int, height: Int)
    external fun onTouch(action: Int, x: Float, y: Float)
    external fun setVirtualInput(x: Float, y: Float, buttons: Int)
    external fun setGamepadMove(x: Float, y: Float)
    external fun setMotionInput(yawRate: Float, pitchRate: Float)
    external fun setKeyState(keyCode: Int, pressed: Boolean)
    external fun onAppResume()
    external fun onAppPause()
    external fun onGlContextChanged(ready: Boolean)
    external fun setSurface(surface: Surface?)
    external fun mountGameData(path: String): Boolean
    external fun unmountGameData()
    external fun getGameDataStatus(): String
    external fun configureGraphics(width: Int, height: Int, fpsCap: Int, renderScale: Float, shadows: Boolean, reflections: Boolean, textureQuality: Int, viewDistance: Int, antiAliasing: Int, memoryBudgetMb: Int, postProcessing: Boolean, textureStreaming: Boolean, adaptiveMemory: Boolean)
}
