package com.matrix.gtasan

import android.content.Context
import android.net.Uri
import androidx.documentfile.provider.DocumentFile
import java.io.File
import java.io.FileOutputStream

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
                check(dir.mkdirs() || dir.isDirectory) { "Could not create import folder" }
                node.listFiles().forEach { copyNode(it, dir, depth + 1) }
            } else if (node.isFile) {
                count++
                check(count <= MAX_FILES) { "Too many files" }
                val out = File(target, cleanName(node.name ?: "file"))
                check(out.canonicalPath.startsWith(destination.canonicalPath + File.separator)) {
                    "Invalid file path"
                }
                check(!out.exists()) { "Import contains duplicate file names" }
                context.contentResolver.openInputStream(node.uri).use { input ->
                    requireNotNull(input) { "Cannot read selected file" }
                    FileOutputStream(out).use { output ->
                        val buffer = ByteArray(64 * 1024)
                        while (true) {
                            val n = input.read(buffer)
                            if (n < 0) break
                            bytes += n
                            check(bytes <= MAX_UNPACKED_BYTES) {
                                "Import exceeds 12 GB safety limit"
                            }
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
        val stats = context.contentResolver.openInputStream(uri).use { raw ->
            requireNotNull(raw) { "ZIP file could not be opened" }
            ZipArchiveExtractor.extract(raw, destination)
        }
        return commitImport(destination, stats.fileCount, stats.unpackedBytes)
    }

    /** Keep the current game data intact until the new import is validated. */
    private fun freshDestination(context: Context): File {
        val dir = File(context.filesDir, "game-data.importing")
        if (dir.exists()) check(dir.deleteRecursively()) {
            "Could not clear previous temporary import"
        }
        check(dir.mkdirs() || dir.isDirectory) { "Could not create temporary import folder" }
        return dir.canonicalFile
    }

    private fun commitImport(staging: File, count: Int, bytes: Long): String {
        val report = GameLayoutValidator.validate(staging, count, bytes)
        check(report.startsWith("Validated:")) { report }
        val current = File(staging.parentFile, "game-data")
        val backup = File(staging.parentFile, "game-data.previous")
        if (backup.exists()) check(backup.deleteRecursively()) {
            "Could not clear previous backup"
        }

        val hadCurrent = current.exists()
        if (hadCurrent) check(current.renameTo(backup)) {
            "Could not preserve current game data"
        }
        if (!staging.renameTo(current)) {
            if (hadCurrent) backup.renameTo(current)
            error("Could not activate imported game data; previous data was restored")
        }
        if (backup.exists()) backup.deleteRecursively()
        return report
    }

    private fun cleanName(name: String): String {
        val cleaned = name.replace('/', '_').replace('\\', '_').trim()
        require(cleaned.isNotEmpty() && cleaned != "." && cleaned != "..") {
            "Invalid file name"
        }
        return cleaned
    }
}
