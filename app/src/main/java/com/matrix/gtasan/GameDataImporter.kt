package com.matrix.gtasan

import android.content.Context
import android.net.Uri
import androidx.documentfile.provider.DocumentFile
import java.io.File
import java.io.FileOutputStream
import java.io.BufferedInputStream
import java.io.BufferedOutputStream

/**
 * Copies user-selected PC game data into app-private storage.
 * It never downloads or bundles proprietary Rockstar files.
 */
object GameDataImporter {
    private const val MAX_FILES = 12000
    private const val MAX_UNPACKED_BYTES = 12L * 1024L * 1024L * 1024L
    private const val COPY_BUFFER_BYTES = 1024 * 1024

    fun importFolder(
        context: Context,
        uri: Uri,
        onProgress: (percent: Int, copiedBytes: Long, totalBytes: Long, phase: String) -> Unit = { _, _, _, _ -> }
    ): String {
        val source = DocumentFile.fromTreeUri(context, uri)
            ?: return "Folder could not be opened"
        val destination = freshDestination(context)
        var totalFiles = 0
        var totalBytes = 0L

        // Pre-scan first so the progress percentage is based on actual source
        // file sizes whenever the SAF provider exposes them.
        fun measure(node: DocumentFile, depth: Int) {
            require(depth <= 20) { "Folder nesting is too deep" }
            if (node.isDirectory) {
                node.listFiles().forEach { measure(it, depth + 1) }
            } else if (node.isFile) {
                totalFiles++
                check(totalFiles <= MAX_FILES) { "Too many files" }
                val length = node.length().coerceAtLeast(0L)
                totalBytes = Math.addExact(totalBytes, length)
                check(totalBytes <= MAX_UNPACKED_BYTES) {
                    "Import exceeds 12 GB safety limit"
                }
                if (totalFiles == 1 || totalFiles % 64 == 0) {
                    onProgress(0, 0L, totalBytes, "Scanning folder • $totalFiles files")
                }
            }
        }

        var copiedFiles = 0
        var copiedBytes = 0L
        var lastProgressAt = 0L
        var lastProgressPercent = -1
        fun reportCopyProgress(phase: String = "Copying files", force: Boolean = false) {
            val percent: Int = when {
                totalBytes > 0L ->
                    ((copiedBytes.coerceAtMost(totalBytes) * 99L) / totalBytes).toInt()
                totalFiles > 0 ->
                    ((copiedFiles * 99L) / totalFiles).toInt()
                else -> 0
            }
            val now = android.os.SystemClock.elapsedRealtime()
            if (force || percent != lastProgressPercent || now - lastProgressAt >= 250L) {
                onProgress(percent.coerceIn(0, 99), copiedBytes, totalBytes, phase)
                lastProgressAt = now
                lastProgressPercent = percent
            }
        }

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
                val out = File(target, cleanName(node.name ?: "file"))
                check(out.canonicalPath.startsWith(destination.canonicalPath + File.separator)) {
                    "Invalid file path"
                }
                check(!out.exists()) { "Import contains duplicate file names" }
                context.contentResolver.openInputStream(node.uri).use { raw ->
                    requireNotNull(raw) { "Cannot read selected file" }
                    BufferedInputStream(raw, COPY_BUFFER_BYTES).use { input ->
                        BufferedOutputStream(FileOutputStream(out), COPY_BUFFER_BYTES).use { output ->
                            val buffer = ByteArray(COPY_BUFFER_BYTES)
                            while (true) {
                                val n = input.read(buffer)
                                if (n < 0) break
                                copiedBytes = Math.addExact(copiedBytes, n.toLong())
                                check(copiedBytes <= MAX_UNPACKED_BYTES) {
                                    "Import exceeds 12 GB safety limit"
                                }
                                output.write(buffer, 0, n)
                                reportCopyProgress()
                            }
                        }
                    }
                }
                copiedFiles++
                reportCopyProgress()
            }
        }

        return ImportStaging.onFailure(destination) {
            onProgress(0, 0L, 0L, "Scanning folder")
            source.listFiles().forEach { measure(it, 0) }
            onProgress(0, 0L, totalBytes, "Starting copy • $totalFiles files")
            source.listFiles().forEach { copyNode(it, destination, 0) }
            onProgress(99, copiedBytes, totalBytes, "Validating game files")
            val result = commitImport(destination, copiedFiles, copiedBytes)
            onProgress(100, copiedBytes, totalBytes, "Import complete")
            result
        }
    }

    fun importZip(context: Context, uri: Uri): String {
        val destination = freshDestination(context)
        return ImportStaging.onFailure(destination) {
            val stats = context.contentResolver.openInputStream(uri).use { raw ->
                requireNotNull(raw) { "ZIP file could not be opened" }
                ZipArchiveExtractor.extract(raw, destination)
            }
            commitImport(destination, stats.fileCount, stats.unpackedBytes)
        }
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
        GameDataCommitter.activate(staging, current, backup)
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
