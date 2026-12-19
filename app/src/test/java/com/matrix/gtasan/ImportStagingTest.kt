package com.matrix.gtasan

import java.io.File
import org.junit.Assert.assertFalse
import org.junit.Assert.assertSame
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

class ImportStagingTest {
    @get:Rule
    val temporaryFolder = TemporaryFolder()

    @Test
    fun removesPartialFilesWhenImportFails() {
        val staging = temporaryFolder.newFolder("failed-import")
        File(staging, "partial.bin").writeText("partial")

        val failure = IllegalStateException("copy failed")
        val thrown = try {
            ImportStaging.onFailure(staging) {
                File(staging, "more-partial.bin").writeText("partial")
                throw failure
            }
            null
        } catch (caught: IllegalStateException) {
            caught
        }

        assertSame(failure, thrown)
        assertFalse(staging.exists())
    }

    @Test
    fun keepsStagingWhenOperationSucceeds() {
        val staging = temporaryFolder.newFolder("successful-import")
        val payload = File(staging, "game.dat")

        val result = ImportStaging.onFailure(staging) {
            payload.writeText("valid")
            "validated"
        }

        assertTrue(result == "validated")
        assertTrue(payload.isFile)
        assertTrue(staging.isDirectory)
    }
}
