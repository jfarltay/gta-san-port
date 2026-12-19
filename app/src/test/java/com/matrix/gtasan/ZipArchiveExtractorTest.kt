package com.matrix.gtasan

import java.io.ByteArrayInputStream
import java.io.ByteArrayOutputStream
import java.io.File
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

class ZipArchiveExtractorTest {
    @get:Rule
    val temporaryFolder = TemporaryFolder()

    @Test
    fun extractsNestedFilesAndReportsTotals() {
        val destination = temporaryFolder.newFolder("out")
        val stats = extract(
            destination,
            "game/gta_sa.exe" to "exe",
            "game/data/gta.dat" to "data",
            "game/models/gta3.img" to "models",
            "game/audio/streams/adf" to "audio"
        )

        assertEquals(4, stats.fileCount)
        assertEquals(18L, stats.unpackedBytes)
        assertEquals("exe", File(destination, "game/gta_sa.exe").readText())
        assertEquals("data", File(destination, "game/data/gta.dat").readText())
    }

    @Test
    fun rejectsDuplicatePathsAfterSeparatorNormalization() {
        val destination = temporaryFolder.newFolder("duplicate")
        assertRejected(destination, listOf("folder\\file.txt" to "one", "folder/file.txt" to "two"))
    }

    @Test
    fun rejectsFileThenChildPathConflict() {
        val destination = temporaryFolder.newFolder("file-parent")
        assertRejected(destination, listOf("folder" to "file", "folder/child.txt" to "child"))
    }

    @Test
    fun rejectsChildThenFileParentConflict() {
        val destination = temporaryFolder.newFolder("parent-file")
        assertRejected(destination, listOf("folder/child.txt" to "child", "folder" to "file"))
    }

    @Test
    fun rejectsTraversalBeforeWritingOutsideDestination() {
        val destination = temporaryFolder.newFolder("traversal")
        val outside = File(temporaryFolder.root, "outside.txt")
        assertRejected(destination, listOf("../outside.txt" to "bad"))
        assertFalse(outside.exists())
    }

    @Test
    fun enforcesFileCountLimit() {
        val destination = temporaryFolder.newFolder("count-limit")
        val archive = archive("a.txt" to "a", "b.txt" to "b")
        try {
            ZipArchiveExtractor.extract(ByteArrayInputStream(archive), destination, maxFiles = 1)
            throw AssertionError("Expected file-count limit to reject archive")
        } catch (_: IllegalStateException) {
            // Expected.
        }
    }

    @Test
    fun enforcesUnpackedByteLimit() {
        val destination = temporaryFolder.newFolder("byte-limit")
        val archive = archive("large.txt" to "12345")
        try {
            ZipArchiveExtractor.extract(
                ByteArrayInputStream(archive),
                destination,
                maxUnpackedBytes = 4
            )
            throw AssertionError("Expected unpacked-byte limit to reject archive")
        } catch (_: IllegalStateException) {
            // Expected.
        }
    }

    @Test
    fun acceptsExplicitDirectoryEntryBeforeItsChildren() {
        val destination = temporaryFolder.newFolder("directory")
        val bytes = archiveWithDirectory("folder/") { zip ->
            zip.putNextEntry(ZipEntry("folder/a.txt"))
            zip.write("ok".toByteArray())
            zip.closeEntry()
        }
        val stats = ZipArchiveExtractor.extract(ByteArrayInputStream(bytes), destination)
        assertEquals(1, stats.fileCount)
        assertTrue(File(destination, "folder/a.txt").isFile)
    }

    @Test
    fun rejectsCorruptedStoredEntryAndCleansPartialExtraction() {
        val destination = temporaryFolder.newFolder("corrupt-crc")
        val archive = storedArchive("game/data.bin", "payload")
        val corrupted = archive.copyOf()
        val nameLength = (corrupted[26].toInt() and 0xff) or
            ((corrupted[27].toInt() and 0xff) shl 8)
        val extraLength = (corrupted[28].toInt() and 0xff) or
            ((corrupted[29].toInt() and 0xff) shl 8)
        val dataOffset = 30 + nameLength + extraLength
        corrupted[dataOffset] = (corrupted[dataOffset].toInt() xor 0x01).toByte()

        try {
            ZipArchiveExtractor.extract(ByteArrayInputStream(corrupted), destination)
            throw AssertionError("Expected corrupted ZIP entry to be rejected")
        } catch (_: java.util.zip.ZipException) {
            // CRC mismatch is expected.
        }

        assertTrue(destination.listFiles()?.isEmpty() == true)
    }

    @Test
    fun rejectsNonZipInputAndLeavesStagingEmpty() {
        val destination = temporaryFolder.newFolder("not-a-zip")
        try {
            ZipArchiveExtractor.extract(
                ByteArrayInputStream("not a zip archive".toByteArray()),
                destination
            )
            throw AssertionError("Expected non-ZIP input to be rejected")
        } catch (_: IllegalStateException) {
            // Expected.
        }
        assertTrue(destination.listFiles()?.isEmpty() == true)
    }

    @Test
    fun rejectsNonEmptyDestinationBeforeExtraction() {
        val destination = temporaryFolder.newFolder("not-empty")
        File(destination, "keep.txt").writeText("keep")
        try {
            ZipArchiveExtractor.extract(ByteArrayInputStream(archive("a.txt" to "a")), destination)
            throw AssertionError("Expected non-empty staging folder to be rejected")
        } catch (_: IllegalStateException) {
            // Expected; existing files must not be touched.
        }
        assertEquals("keep", File(destination, "keep.txt").readText())
    }

    private fun assertRejected(destination: File, entries: List<Pair<String, String>>) {
        try {
            ZipArchiveExtractor.extract(ByteArrayInputStream(archive(*entries.toTypedArray())), destination)
            throw AssertionError("Expected unsafe archive to be rejected")
        } catch (_: IllegalArgumentException) {
            // Invalid path components are expected to be rejected.
        } catch (_: IllegalStateException) {
            // Duplicate and file/directory conflicts are expected to be rejected.
        }
    }

    private fun extract(destination: File, vararg entries: Pair<String, String>): ZipImportStats =
        ZipArchiveExtractor.extract(ByteArrayInputStream(archive(*entries)), destination)

    private fun archive(vararg entries: Pair<String, String>): ByteArray {
        val output = ByteArrayOutputStream()
        ZipOutputStream(output).use { zip ->
            entries.forEach { (name, content) ->
                zip.putNextEntry(ZipEntry(name))
                zip.write(content.toByteArray())
                zip.closeEntry()
            }
        }
        return output.toByteArray()
    }

    private fun storedArchive(name: String, content: String): ByteArray {
        val data = content.toByteArray()
        val crc = java.util.zip.CRC32().apply { update(data) }.value
        val output = ByteArrayOutputStream()
        ZipOutputStream(output).use { zip ->
            val entry = ZipEntry(name).apply {
                method = ZipEntry.STORED
                size = data.size.toLong()
                compressedSize = data.size.toLong()
                this.crc = crc
            }
            zip.putNextEntry(entry)
            zip.write(data)
            zip.closeEntry()
        }
        return output.toByteArray()
    }

    private fun archiveWithDirectory(name: String, addEntries: (ZipOutputStream) -> Unit): ByteArray {
        val output = ByteArrayOutputStream()
        ZipOutputStream(output).use { zip ->
            zip.putNextEntry(ZipEntry(name))
            zip.closeEntry()
            addEntries(zip)
        }
        return output.toByteArray()
    }
}
