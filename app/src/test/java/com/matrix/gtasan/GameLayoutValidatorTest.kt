package com.matrix.gtasan

import java.io.File
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

class GameLayoutValidatorTest {
    @get:Rule
    val temporaryFolder = TemporaryFolder()

    @Test
    fun acceptsCompleteGameFolderAtRoot() {
        val root = temporaryFolder.newFolder("game")
        createGameLayout(root)
        assertTrue(GameLayoutValidator.validate(root, 5, 2L * 1024L * 1024L).startsWith("Validated:"))
    }

    @Test
    fun acceptsGameFolderNestedInsideArchiveDirectory() {
        val root = temporaryFolder.newFolder("archive")
        createGameLayout(File(root, "Grand Theft Auto San Andreas"))
        assertTrue(GameLayoutValidator.validate(root, 5, 100).startsWith("Validated:"))
    }

    @Test
    fun matchesRequiredNamesWithoutCaseSensitivity() {
        val root = temporaryFolder.newFolder("mixed-case")
        File(root, "GTA_SA.EXE").writeText("exe")
        File(root, "DaTa").mkdirs()
        File(root, "DaTa/GTA.DAT").writeText("dat")
        File(root, "MoDeLs").mkdirs()
        File(root, "MoDeLs/GTA3.IMG").writeText("img")
        File(root, "AuDiO").mkdirs()
        writePcVersionMarker(File(root, "MoDeLs/coll/peds.col"))
        assertTrue(GameLayoutValidator.validate(root, 5, 10).startsWith("Validated:"))
    }

    @Test
    fun rejectsRequiredFilesSplitAcrossDifferentFolders() {
        val root = temporaryFolder.newFolder("split")
        File(root, "gta_sa.exe").writeText("exe")
        File(root, "data").mkdirs()
        File(root, "data/gta.dat").writeText("dat")

        val other = File(root, "unrelated")
        createGameLayout(other)
        File(other, "gta_sa.exe").delete()

        assertFalse(GameLayoutValidator.validate(root, 4, 10).startsWith("Validated:"))
    }

    @Test
    fun reportsMissingRequiredFiles() {
        val root = temporaryFolder.newFolder("incomplete")
        File(root, "gta_sa.exe").writeText("exe")
        val report = GameLayoutValidator.validate(root, 1, 10)
        assertFalse(report.startsWith("Validated:"))
        assertTrue(report.contains("data/"))
        assertTrue(report.contains("models/"))
        assertTrue(report.contains("audio/"))
    }

    private fun createGameLayout(root: File) {
        check(root.mkdirs() || root.isDirectory)
        File(root, "gta_sa.exe").writeText("exe")
        File(root, "data").mkdirs()
        File(root, "data/gta.dat").writeText("dat")
        File(root, "models").mkdirs()
        File(root, "models/gta3.img").writeText("img")
        File(root, "audio").mkdirs()
        writePcVersionMarker(File(root, "models/coll/peds.col"))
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
