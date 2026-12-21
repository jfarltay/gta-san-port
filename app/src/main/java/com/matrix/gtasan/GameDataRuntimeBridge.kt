package com.matrix.gtasan

import java.io.File

/**
 * Reconnects the validated app-private game-data directory to the native file adapter.
 * The native mount is accepted only when its own required-file check succeeds.
 */
internal object GameDataRuntimeBridge {
    fun mount(
        gameDataRoot: File,
        mountNative: (String) -> Boolean,
        nativeStatus: () -> String,
        unmountNative: () -> Unit
    ): String {
        val localStatus = GameDataStatus.inspect(gameDataRoot)
        if (!localStatus.startsWith("Ready")) {
            unmountNative()
            return "$localStatus • native mount skipped"
        }

        val canonicalRoot = gameDataRoot.canonicalPath
        if (!mountNative(canonicalRoot)) {
            unmountNative()
            return "$localStatus • native mount failed"
        }

        val validation = nativeStatus()
        if (validation != "valid") {
            unmountNative()
            return "$localStatus • native validation failed: $validation"
        }

        return "$localStatus • native files: valid"
    }
}
