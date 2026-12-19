package com.matrix.gtasan

import android.content.Context
import android.net.Uri
import androidx.documentfile.provider.DocumentFile
import java.io.File
import java.io.FileOutputStream
import java.util.zip.ZipInputStream

/**
 * Copies user-selected PC game data into app-private storage.
 * It never downloads or bundles proprietary Rockstar files.
 */
object GameDataImporter {
    private const val MAX_FILES = 12000
    private const val MAX_UNPACKED_BYTES = 12L * 1024L * 1024L * 1024L

    fun importFolder(context: Context, uri: Uri): String {
        val source = DocumentFile.fromTreeUri(context, uri)
            ?: return "Folder could not be opened"
        val destination = freshDestination(context)
        var count = 0
        var bytes = 0L

        fun copyNode(node: DocumentFile, target: File, depth: Int) {
            require(depth <= 20) { "Folder nesting is too deep" }
            if (node.isDirectory) {
                val safeName = cleanName(node.name ?: "folder")
                val dir = File(target, safeName)
                check(dir.canonicalPath.startsWith(destination.canonicalPath + File.separator) ||
                    dir.canonicalPath == destination.canonicalPath) { "Invalid folder path" }
                dir.mkdirs()
                node.listFiles().forEach { copyNode(it, dir, depth + 1) }
            } else if (node.isFile) {
                count++
                check(count <= MAX_FILES) { "Too many files" }
                val out = File(target, cleanName(node.name ?: "file"))
                check(out.canonicalPath.startsWith(destination.canonicalPath + File.separator)) { "Invalid file path" }
                check(!out.exists()) { "Import contains duplicate file names" }
                context.contentResolver.openInputStream(node.uri).use { input ->
                    requireNotNull(input) { "Cannot read selected file" }
                    FileOutputStream(out).use { output ->
                        val buffer = ByteArray(64 * 1024)
                        while (true) {
                            val n = input.read(buffer)
                            if (n < 0) break
                            bytes += n
                            check(bytes <= MAX_UNPACKED_BYTES) { "Import exceeds 12 GB safety limit" }
                            output.write(buffer, 0, n)
                        }
                    }
                }
            }
        }
        source.listFiles().forEach { copyNode(it, destination, 0) }
        return commitImport(destination, count, bytes)
    }

    fun importZip(context: Context, uri: Uri): String {
        val destination = freshDestination(context)
        var count = 0
        var bytes = 0L
        context.contentResolver.openInputStream(uri).use { raw ->
            requireNotNull(raw) { "ZIP file could not be opened" }
            ZipInputStream(raw.buffered()).use { zip ->
                while (true) {
                    val entry = zip.nextEntry ?: break
                    val name = normalizeZipEntryName(entry.name)
                    val out = File(destination, name).canonicalFile
                    check(out.path.startsWith(destination.canonicalPath + File.separator)) {
                        "ZIP path escapes import folder"
                    }
                    if (entry.isDirectory) {
                        check(!out.exists() || out.isDirectory) {
                            "ZIP path conflicts with an existing file"
                        }
                        check(out.mkdirs() || out.isDirectory) {
                            "Could not create ZIP directory"
                        }
                    } else {
                        count++
                        check(count <= MAX_FILES) { "ZIP contains too many files" }
                        check(!out.exists()) { "ZIP contains duplicate paths or a file/directory conflict" }
                        val parent = out.parentFile
                            ?: error("ZIP entry has no parent directory")
                        check(parent.mkdirs() || parent.isDirectory) {
                            "ZIP path conflicts with an existing file"
                        }
                        check(parent.isDirectory) { "ZIP parent is not a directory" }
                        FileOutputStream(out).use { output ->
                            val buffer = ByteArray(64 * 1024)
                            while (true) {
                                val n = zip.read(buffer)
                                if (n < 0) break
                                bytes += n
                                check(bytes <= MAX_UNPACKED_BYTES) { "ZIP expands beyond 12 GB safety limit" }
                                output.write(buffer, 0, n)
                            }
                        }
                    }
                    zip.closeEntry()
                }
            }
        }
        return commitImport(destination, count, bytes)
    }

    /**
     * Import into a staging directory. The current game-data folder is kept intact
     * until the new copy has completed, so an interrupted import cannot erase it.
     */
    private fun freshDestination(context: Context): File {
        val dir = File(context.filesDir, "game-data.importing")
        if (dir.exists()) check(dir.deleteRecursively()) { "Could not clear previous temporary import" }
        check(dir.mkdirs() || dir.isDirectory) { "Could not create temporary import folder" }
        return dir.canonicalFile
    }

    private fun commitImport(staging: File, count: Int, bytes: Long): String {
        val report = validate(staging, count, bytes)
        // Never replace a previously valid installation with a partial selection.
        check(report.startsWith("Validated:")) { report }
        val current = File(staging.parentFile, "game-data")
        val backup = File(staging.parentFile, "game-data.previous")
        if (backup.exists()) check(backup.deleteRecursively()) { "Could not clear previous backup" }

        val hadCurrent = current.exists()
        if (hadCurrent) check(current.renameTo(backup)) { "Could not preserve current game data" }
        if (!staging.renameTo(current)) {
            if (hadCurrent) backup.renameTo(current)
            error("Could not activate imported game data; previous data was restored")
        }
        if (backup.exists()) backup.deleteRecursively()
        return report
    }

    /**
     * Accepts ordinary relative ZIP paths while rejecting traversal, drive/ADS
     * syntax, empty components, and excessively deep directory trees.
     */
    private fun normalizeZipEntryName(entryName: String): String {
        val raw = entryName.replace('\\', '/')
        check(raw.isNotBlank() && !raw.startsWith('/')) {
            "ZIP contains an empty or absolute path"
        }
        val withoutTrailingSlash = if (raw.endsWith('/')) raw.dropLast(1) else raw
        val segments = withoutTrailingSlash.split('/')
        check(segments.isNotEmpty() && segments.size <= 32) {
            "ZIP path nesting is too deep"
        }
        check(segments.all { segment ->
            segment.isNotEmpty() && segment != "." && segment != ".." &&
                !segment.contains(':') && !segment.contains('\u0000')
        }) {
            "ZIP contains an unsafe path component"
        }
        return segments.joinToString("/")
    }

    private fun cleanName(name: String): String {
        val cleaned = name.replace('/', '_').replace('\\', '_').trim()
        require(cleaned.isNotEmpty() && cleaned != "." && cleaned != "..") { "Invalid file name" }
        return cleaned
    }

    private fun validate(root: File, count: Int, bytes: Long): String {
        // Accept either the game folder itself or an archive/folder containing it
        // one or more levels below, but require all core files to share one root.
        val candidates = sequenceOf(root) + root.walkTopDown().filter { it.isDirectory }
        var hasExecutable = false
        var hasData = false
        var hasGtaDat = false
        var hasModels = false
        var hasGta3Img = false
        var hasAudio = false
        var completeLayout = false

        for (candidate in candidates) {
            val executable = File(candidate, "gta_sa.exe").isFile ||
                candidate.listFiles()?.any { it.isFile && it.name.equals("gta_sa.exe", ignoreCase = true) } == true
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

            if (dataDir != null && modelsDir != null && audioDir != null && gtaDat && gta3Img) {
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
            "Imported $count files, but incomplete: ${missing.joinToString(", ")}. Choose the actual PC game folder/ZIP."
        }
    }
}
