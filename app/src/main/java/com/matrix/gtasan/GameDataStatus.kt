package com.matrix.gtasan

import java.io.File

/**
 * Derives the launcher status from the installed game files, not a saved preference.
 * This keeps the status correct after app restarts and Activity recreation.
 */
internal object GameDataStatus {
    fun inspect(gameData: File): String {
        if (!gameData.exists() || !gameData.isDirectory) return "Not imported"
        val files = gameData.walkTopDown().filter { it.isFile }.toList()
        if (files.isEmpty()) return "Incomplete game data • no files found"
        val bytes = files.sumOf { it.length() }
        val report = GameLayoutValidator.validate(gameData, files.size, bytes)
        return if (report.startsWith("Validated:")) {
            "Ready • ${files.size} files • ${bytes / (1024 * 1024)} MB"
        } else {
            "Incomplete • " + report.substringAfter("incomplete:").trim()
        }
    }
}
