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
                    val name = entry.name.replace('\\', '/')
                    check(!name.startsWith("/") && !name.split('/').any { it == ".." }) {
                        "ZIP contains an unsafe path"
                    }
                    val out = File(destination, name).canonicalFile
                    check(out.path.startsWith(destination.canonicalPath + File.separator) ||
                        out.path == destination.canonicalPath) { "ZIP path escapes import folder" }
                    if (entry.isDirectory) {
                        out.mkdirs()
                    } else {
                        count++
                        check(count <= MAX_FILES) { "ZIP contains too many files" }
                        check(!out.exists()) { "ZIP contains duplicate paths" }
                        out.parentFile?.mkdirs()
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

    private fun cleanName(name: String): String {
        val cleaned = name.replace('/', '_').replace('\\', '_').trim()
        require(cleaned.isNotEmpty() && cleaned != "." && cleaned != "..") { "Invalid file name" }
        return cleaned
    }

    private fun validate(root: File, count: Int, bytes: Long): String {
        fun containsFile(name: String): Boolean =
            root.walkTopDown().any { it.isFile && it.name.equals(name, ignoreCase = true) }
        fun containsDir(name: String): Boolean =
            root.walkTopDown().any { it.isDirectory && it.name.equals(name, ignoreCase = true) }

        fun containsRelativeFile(path: String): Boolean =
            root.walkTopDown().any { file ->
                file.isFile && file.relativeTo(root).invariantSeparatorsPath.equals(path, ignoreCase = true)
            }

        val executable = containsFile("gta_sa.exe")
        val data = containsDir("data")
        val models = containsDir("models")
        val audio = containsDir("audio")
        val gtaDat = containsRelativeFile("data/gta.dat")
        val gta3Img = containsRelativeFile("models/gta3.img")
        val missing = mutableListOf<String>()
        if (!executable) missing += "gta_sa.exe"
        if (!data) missing += "data/"
        if (!gtaDat) missing += "data/gta.dat"
        if (!models) missing += "models/"
        if (!gta3Img) missing += "models/gta3.img"
        if (!audio) missing += "audio/"

        return if (missing.isEmpty()) {
            "Validated: $count files • ${bytes / (1024 * 1024)} MB copied. Ready for engine integration."
        } else {
            "Imported $count files, but incomplete: ${missing.joinToString(", ")}. Choose the actual PC game folder/ZIP."
        }
    }
}
