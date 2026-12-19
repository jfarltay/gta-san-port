package com.matrix.gtasan

import java.io.File

object GameValidator {
    data class Result(val valid: Boolean, val missing: List<String>)

    private val required = listOf("models", "data", "audio")
    private val requiredFiles = listOf("data/gta.dat")

    fun missingTopLevel(names: Set<String>): List<String> =
        required.filter { expected -> names.none { it.equals(expected, ignoreCase = true) } }

    fun validateDirectory(directory: File): Result {
        val missing = mutableListOf<String>()
        required.forEach { if (!File(directory, it).isDirectory) missing += "$it/" }
        requiredFiles.forEach { if (!File(directory, it).isFile) missing += it }
        if (File(directory, "models").isDirectory &&
            !File(directory, "models/gta3.img").isFile) missing += "models/gta3.img"
        return Result(missing.isEmpty(), missing)
    }
}
