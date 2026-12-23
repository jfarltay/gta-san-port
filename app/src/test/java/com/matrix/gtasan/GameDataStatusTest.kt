package com.matrix.gtasan

import java.io.File
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

class GameDataStatusTest {
    @get:Rule
    val temporaryFolder = TemporaryFolder()

    @Test
    fun reportsNotImportedWhenGameDirectoryIsMissing() {
        val missing = File(temporaryFolder.root, "game-data")
        assertEquals("Not imported", GameDataStatus.inspect(missing))
    }

    @Test
    fun reportsIncompleteWhenDirectoryHasNoGameFiles() {
        val empty = temporaryFolder.newFolder("game-data")
        assertTrue(GameDataStatus.inspect(empty).startsWith("Incomplete"))
    }

    @Test
    fun reportsReadyWhenRequiredGameLayoutExists() {
        val root = temporaryFolder.newFolder("game-data")
        File(root, "gta_sa.exe").writeText("exe")
        File(root, "data").mkdirs()
        File(root, "data/gta.dat").writeText("dat")
        File(root, "models").mkdirs()
        File(root, "models/gta3.img").writeText("img")
        File(root, "audio").mkdirs()
        writePcVersionMarker(File(root, "models/coll/peds.col"))

        assertTrue(GameDataStatus.inspect(root).startsWith("Ready"))
    }

    @Test
    fun statusUsesActualInstalledDirectoryAfterNestedImport() {
        val root = temporaryFolder.newFolder("game-data")
        val nested = File(root, "Grand Theft Auto San Andreas")
        nested.mkdirs()
        File(nested, "gta_sa.exe").writeText("exe")
        File(nested, "data").mkdirs()
        File(nested, "data/gta.dat").writeText("dat")
        File(nested, "models").mkdirs()
        File(nested, "models/gta3.img").writeText("img")
        File(nested, "audio").mkdirs()
        writePcVersionMarker(File(nested, "models/coll/peds.col"))

        assertTrue(GameDataStatus.inspect(root).startsWith("Ready"))
    }

    @Test
    fun reportsIncompleteWhenRequiredFilesAreMissing() {
        val root = temporaryFolder.newFolder("game-data")
        File(root, "gta_sa.exe").writeText("exe")
        assertTrue(GameDataStatus.inspect(root).startsWith("Incomplete"))
    }

    private fun writePcVersionMarker(file: File) {
        check(file.parentFile?.mkdirs() == true || file.parentFile?.isDirectory == true)
        val bytes = ByteArray(100 + "grandtheftauto3".length * 100)
        "grandtheftauto3".forEachIndexed { index, character ->
            bytes[100 + index * 100] = (character.code + 23).toByte()
        }
        file.writeBytes(bytes)
    }
}
