package com.matrix.gtasan

import java.io.File

/** Validates that the required PC game files belong to one coherent game directory. */
internal object GameLayoutValidator {
    fun validate(root: File, count: Int, bytes: Long): String {
        val candidates = sequenceOf(root) + root.walkTopDown().filter { it.isDirectory }
        var hasExecutable = false
        var hasData = false
        var hasGtaDat = false
        var hasModels = false
        var hasGta3Img = false
        var hasAudio = false
        var completeLayout = false

        for (candidate in candidates) {
            val executable = candidate.listFiles()?.any {
                it.isFile && it.name.equals("gta_sa.exe", ignoreCase = true)
            } == true
            if (!executable) continue

            hasExecutable = true
            val children = candidate.listFiles() ?: emptyArray()
            val dataDir = children.firstOrNull {
                it.isDirectory && it.name.equals("data", ignoreCase = true)
            }
            val modelsDir = children.firstOrNull {
                it.isDirectory && it.name.equals("models", ignoreCase = true)
            }
            val audioDir = children.firstOrNull {
                it.isDirectory && it.name.equals("audio", ignoreCase = true)
            }

            hasData = hasData || dataDir != null
            hasModels = hasModels || modelsDir != null
            hasAudio = hasAudio || audioDir != null
            val gtaDat = dataDir?.listFiles()?.any {
                it.isFile && it.name.equals("gta.dat", ignoreCase = true)
            } == true
            val gta3Img = modelsDir?.listFiles()?.any {
                it.isFile && it.name.equals("gta3.img", ignoreCase = true)
            } == true
            hasGtaDat = hasGtaDat || gtaDat
            hasGta3Img = hasGta3Img || gta3Img

            if (dataDir != null && modelsDir != null && audioDir != null &&
                gtaDat && gta3Img) {
                completeLayout = true
                break
            }
        }

        val missing = mutableListOf<String>()
        if (!hasExecutable) missing += "gta_sa.exe"
        if (!hasData) missing += "data/"
        if (!hasGtaDat) missing += "data/gta.dat"
        if (!hasModels) missing += "models/"
        if (!hasGta3Img) missing += "models/gta3.img"
        if (!hasAudio) missing += "audio/"

        return if (completeLayout) {
            "Validated: $count files • ${bytes / (1024 * 1024)} MB copied. Ready for engine integration."
        } else {
            "Imported $count files, but incomplete: ${missing.joinToString(", ")}. Choose the actual GTA SA PC 1.0 folder/ZIP."
        }
    }
}
