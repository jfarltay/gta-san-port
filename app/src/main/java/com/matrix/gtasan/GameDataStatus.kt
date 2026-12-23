package com.matrix.gtasan

import java.io.File

/**
 * Derives the launcher status from the installed game files, not a saved preference.
 * This keeps the status correct after app restarts and Activity recreation.
 */
internal object GameDataStatus {
    fun inspect(gameData: File): String {
        if (!gameData.exists() || !gameData.isDirectory) return "Not imported"
        // Inspect only required layout entries; avoid walking every asset on each refresh.
        val report = GameLayoutValidator.validate(gameData, 0, 0)
        return if (report.startsWith("Validated:")) {
            "Ready • GTA San Andreas data folder validated"
        } else {
            "Incomplete • " + report.substringAfter("incomplete:").trim()
        }
    }
}
