package com.matrix.gtasan

/**
 * JNI boundary for the future native GTA SA runtime.
 * The current native library is only a bootstrap probe; it is NOT the game engine.
 */
object NativeEngine {
    init {
        System.loadLibrary("gtasan_native")
    }

    external fun getStatus(): String
}
