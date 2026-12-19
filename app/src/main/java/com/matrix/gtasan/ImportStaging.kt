package com.matrix.gtasan

import java.io.File

/** Removes partial staging data when an import operation fails. */
internal object ImportStaging {
    fun <T> onFailure(staging: File, operation: () -> T): T {
        try {
            return operation()
        } catch (failure: Throwable) {
            try {
                if (staging.exists()) staging.deleteRecursively()
            } catch (cleanupFailure: Throwable) {
                failure.addSuppressed(cleanupFailure)
            }
            throw failure
        }
    }
}
