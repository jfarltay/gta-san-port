package com.matrix.gtasan

import android.content.Context
import android.net.Uri
import android.provider.DocumentsContract
import java.io.File
import java.util.zip.ZipInputStream

class GameInstaller(private val context: Context) {
    private val root = File(context.filesDir, "game-data")

    fun importFolder(treeUri: Uri): String {
        return try {
            val children = DocumentsContract.buildChildDocumentsUriUsingTree(
                treeUri, DocumentsContract.getTreeDocumentId(treeUri)
            )
            val projection = arrayOf(DocumentsContract.Document.COLUMN_DISPLAY_NAME)
            val cursor = context.contentResolver.query(children, projection, null, null, null)
            val names = mutableSetOf<String>()
            cursor?.use { while (it.moveToNext()) names += it.getString(0) }
            val required = GameValidator.missingTopLevel(names)
            if (required.isNotEmpty()) {
                "Folder selected, but required items are missing: " + required.joinToString()
            } else {
                "Folder structure looks promising. Full SAF copy and runtime checks are still pending."
            }
        } catch (e: Exception) {
            "Folder check failed: ${e.message ?: "unknown error"}"
        }
    }

    fun importZip(uri: Uri): String {
        return try {
            val staging = File(context.cacheDir, "gta-import-staging").apply {
                deleteRecursively(); mkdirs()
            }
            var count = 0
            context.contentResolver.openInputStream(uri)?.use { input ->
                ZipInputStream(input.buffered()).use { zip ->
                    while (true) {
                        val entry = zip.nextEntry ?: break
                        val out = File(staging, entry.name).canonicalFile
                        if (out != staging.canonicalFile && !out.path.startsWith(staging.canonicalPath + File.separator)) {
                            return "Rejected unsafe ZIP path."
                        }
                        if (entry.isDirectory) out.mkdirs() else {
                            out.parentFile?.mkdirs()
                            out.outputStream().buffered().use { zip.copyTo(it) }
                            count++
                            if (count > MAX_FILES) return "ZIP contains too many files."
                        }
                        zip.closeEntry()
                    }
                }
            } ?: return "Could not open ZIP archive."
            val validation = GameValidator.validateDirectory(staging)
            if (!validation.valid) return "ZIP extracted ($count files), but game data is incomplete: ${validation.missing.joinToString()}"
            root.deleteRecursively()
            if (!staging.renameTo(root)) return "Validation passed, but could not move imported files."
            "Game data imported and basic structure validated ($count files)."
        } catch (e: Exception) {
            "ZIP import failed: ${e.message ?: "unknown error"}"
        }
    }

    companion object { private const val MAX_FILES = 100_000 }
}
