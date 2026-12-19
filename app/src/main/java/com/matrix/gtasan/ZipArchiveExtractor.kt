package com.matrix.gtasan

import java.io.File
import java.io.FileOutputStream
import java.io.InputStream
import java.util.zip.ZipInputStream

internal data class ZipImportStats(val fileCount: Int, val unpackedBytes: Long)

/** ZIP extraction isolated from Android APIs so archive safety can be unit-tested. */
internal object ZipArchiveExtractor {
    private const val DEFAULT_MAX_FILES = 12000
    private const val DEFAULT_MAX_UNPACKED_BYTES = 12L * 1024L * 1024L * 1024L

    fun extract(
        input: InputStream,
        destination: File,
        maxFiles: Int = DEFAULT_MAX_FILES,
        maxUnpackedBytes: Long = DEFAULT_MAX_UNPACKED_BYTES
    ): ZipImportStats {
        require(maxFiles > 0) { "File limit must be positive" }
        require(maxUnpackedBytes >= 0) { "Byte limit cannot be negative" }
        check(destination.mkdirs() || destination.isDirectory) {
            "Could not create ZIP destination"
        }
        val root = destination.canonicalFile
        check(root.listFiles()?.isEmpty() == true) {
            "ZIP destination must be an empty staging folder"
        }
        var count = 0
        var bytes = 0L
        var entryCount = 0

        try {
            ZipInputStream(input.buffered()).use { zip ->
                while (true) {
                    val entry = zip.nextEntry ?: break
                    entryCount++
                    val name = ZipEntryPathValidator.normalize(entry.name)
                    val out = File(root, name).canonicalFile
                    check(out.path.startsWith(root.path + File.separator)) {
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
                        check(count <= maxFiles) { "ZIP contains too many files" }
                        check(!out.exists()) {
                            "ZIP contains duplicate paths or a file/directory conflict"
                        }
                        val parent = out.parentFile ?: error("ZIP entry has no parent directory")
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
                                check(bytes <= maxUnpackedBytes) {
                                    "ZIP expands beyond configured safety limit"
                                }
                                output.write(buffer, 0, n)
                            }
                        }
                    }
                    zip.closeEntry()
                }
            }
            check(entryCount > 0) { "Selected file is not a readable ZIP archive" }
            return ZipImportStats(count, bytes)
        } catch (failure: Exception) {
            // This folder is a dedicated staging area; never leave a partial import behind.
            root.listFiles()?.forEach { child ->
                if (child.exists()) child.deleteRecursively()
            }
            throw failure
        }
    }
}
