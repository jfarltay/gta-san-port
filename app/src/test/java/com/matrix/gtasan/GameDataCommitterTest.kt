package com.matrix.gtasan

import java.io.File
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

class GameDataCommitterTest {
    @get:Rule
    val temporaryFolder = TemporaryFolder()

    @Test
    fun replacesCurrentDataAndRemovesBackupAfterSuccessfulActivation() {
        val root = temporaryFolder.newFolder("success")
        val staging = File(root, "game-data.importing").apply { mkdirs() }
        val current = File(root, "game-data").apply { mkdirs() }
        val backup = File(root, "game-data.previous")
        File(staging, "new.txt").writeText("new")
        File(current, "old.txt").writeText("old")

        GameDataCommitter.activate(staging, current, backup)

        assertTrue(File(current, "new.txt").isFile)
        assertFalse(File(current, "old.txt").exists())
        assertFalse(staging.exists())
        assertFalse(backup.exists())
    }

    @Test
    fun restoresPreviousDataWhenStagingActivationFails() {
        val root = temporaryFolder.newFolder("rollback")
        val staging = File(root, "game-data.importing").apply { mkdirs() }
        val current = File(root, "game-data").apply { mkdirs() }
        val backup = File(root, "game-data.previous")
        File(staging, "new.txt").writeText("new")
        File(current, "old.txt").writeText("old")

        var stagingRenameAttempted = false
        val rename: (File, File) -> Boolean = { source, destination ->
            if (source == staging && destination == current) {
                stagingRenameAttempted = true
                false
            } else source.renameTo(destination)
        }

        val error = try {
            GameDataCommitter.activate(staging, current, backup, rename)
            null
        } catch (failure: IllegalStateException) {
            failure
        }

        assertTrue(stagingRenameAttempted)
        assertTrue(error?.message?.contains("previous data was restored") == true)
        assertTrue(File(current, "old.txt").isFile)
        assertFalse(File(current, "new.txt").exists())
        assertTrue(staging.isDirectory)
        assertFalse(backup.exists())
    }

    @Test
    fun keepsPreviousDataInBackupIfRollbackAlsoFails() {
        val root = temporaryFolder.newFolder("rollback-failure")
        val staging = File(root, "game-data.importing").apply { mkdirs() }
        val current = File(root, "game-data").apply { mkdirs() }
        val backup = File(root, "game-data.previous")
        File(staging, "new.txt").writeText("new")
        File(current, "old.txt").writeText("old")

        val rename: (File, File) -> Boolean = { source, destination ->
            if (source == staging || (source == backup && destination == current)) {
                false
            } else source.renameTo(destination)
        }

        val error = try {
            GameDataCommitter.activate(staging, current, backup, rename)
            null
        } catch (failure: IllegalStateException) {
            failure
        }

        assertTrue(error?.message?.contains("remains in game-data.previous") == true)
        assertTrue(File(backup, "old.txt").isFile)
        assertTrue(staging.isDirectory)
        assertFalse(current.exists())
    }

    @Test
    fun activatesFirstInstallWithoutCreatingBackup() {
        val root = temporaryFolder.newFolder("first-install")
        val staging = File(root, "game-data.importing").apply { mkdirs() }
        val current = File(root, "game-data")
        val backup = File(root, "game-data.previous")
        File(staging, "new.txt").writeText("new")

        GameDataCommitter.activate(staging, current, backup)

        assertEquals("new", File(current, "new.txt").readText())
        assertFalse(backup.exists())
    }
}
