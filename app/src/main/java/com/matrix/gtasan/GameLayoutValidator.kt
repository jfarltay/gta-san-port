package com.matrix.gtasan

import java.io.File
import java.io.RandomAccessFile

/** Validates the same PC game layout and version marker required by native game_data_mount. */
internal object GameLayoutValidator {
    private const val MAX_SCAN_DEPTH = 8
    private const val VERSION_MARKER = "grandtheftauto3"

    fun validate(root: File, count: Int, bytes: Long): String {
        val candidates = sequence {
            yield(root)
            root.walkTopDown().maxDepth(MAX_SCAN_DEPTH).filter { it.isDirectory }.forEach { yield(it) }
        }
        val missing = linkedSetOf<String>()
        var foundExecutable = false
        var foundData = false
        var foundGtaDat = false
        var foundModels = false
        var foundGta3Img = false
        var foundAudio = false
        var foundVersionFile = false
        var validVersionMarker = false

        for (candidate in candidates) {
            val children = candidate.listFiles() ?: continue
            val executable = children.any { it.isFile && it.name.equals("gta_sa.exe", true) }
            if (!executable) continue
            foundExecutable = true

            val dataDir = children.firstOrNull { it.isDirectory && it.name.equals("data", true) }
            val modelsDir = children.firstOrNull { it.isDirectory && it.name.equals("models", true) }
            val audioDir = children.firstOrNull { it.isDirectory && it.name.equals("audio", true) }
            foundData = foundData || dataDir != null
            foundModels = foundModels || modelsDir != null
            foundAudio = foundAudio || audioDir != null

            val gtaDat = dataDir?.listFiles()?.any { it.isFile && it.name.equals("gta.dat", true) } == true
            val gta3Img = modelsDir?.listFiles()?.any { it.isFile && it.name.equals("gta3.img", true) } == true
            val versionFile = File(modelsDir ?: candidate, "coll/peds.col")
            val versionExists = modelsDir != null && versionFile.isFile
            val markerValid = versionExists && hasPcVersionMarker(versionFile)
            foundGtaDat = foundGtaDat || gtaDat
            foundGta3Img = foundGta3Img || gta3Img
            foundVersionFile = foundVersionFile || versionExists
            validVersionMarker = validVersionMarker || markerValid

            if (dataDir != null && modelsDir != null && audioDir != null &&
                gtaDat && gta3Img && markerValid) {
                return "Validated: $count files • ${bytes / (1024 * 1024)} MB copied. PC version marker accepted; ready for native mount."
            }
        }

        if (!foundExecutable) missing += "gta_sa.exe"
        if (!foundData) missing += "data/"
        if (!foundGtaDat) missing += "data/gta.dat"
        if (!foundModels) missing += "models/"
        if (!foundGta3Img) missing += "models/gta3.img"
        if (!foundAudio) missing += "audio/"
        if (!foundVersionFile) missing += "models/coll/peds.col"
        else if (!validVersionMarker) missing += "compatible PC version marker in models/coll/peds.col"

        return "Import copied $count files, but native mount requirements are not met: ${missing.joinToString(", ")}. Select the actual compatible GTA SA PC folder."
    }

    /** Mirrors game_data_mount.cpp: decode one byte at offsets 100 + i*100 by subtracting 23. */
    private fun hasPcVersionMarker(file: File): Boolean = runCatching {
        RandomAccessFile(file, "r").use { input ->
            VERSION_MARKER.forEachIndexed { index, expected ->
                input.seek(100L + index * 100L)
                val encoded = input.read()
                if (encoded < 0 || ((encoded - 23) and 0xff) != expected.code) return false
            }
            true
        }
    }.getOrDefault(false)
}
