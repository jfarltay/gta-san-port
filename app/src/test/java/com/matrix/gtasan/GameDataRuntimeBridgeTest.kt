package com.matrix.gtasan

import java.io.File
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

class GameDataRuntimeBridgeTest {
    @get:Rule
    val temporaryFolder = TemporaryFolder()

    @Test
    fun mountsOnlyValidatedLocalGameDataAndReportsNativeSuccess() {
        val root = completeGameData()
        var mountedPath = ""
        var unmounted = false

        val report = GameDataRuntimeBridge.mount(
            root,
            mountNative = { mountedPath = it; true },
            nativeStatus = { "valid" },
            unmountNative = { unmounted = true }
        )

        assertEquals(root.canonicalPath, mountedPath)
        assertTrue(report.contains("native files: valid"))
        assertFalse(unmounted)
    }

    @Test
    fun skipsAndUnmountsWhenLocalGameDataIsIncomplete() {
        val root = temporaryFolder.newFolder("empty-game")
        var mountCalled = false
        var unmounted = false

        val report = GameDataRuntimeBridge.mount(
            root,
            mountNative = { mountCalled = true; true },
            nativeStatus = { "valid" },
            unmountNative = { unmounted = true }
        )

        assertFalse(mountCalled)
        assertTrue(unmounted)
        assertTrue(report.contains("native mount skipped"))
    }

    @Test
    fun unmountsWhenNativeValidationRejectsTheMountedDirectory() {
        val root = completeGameData()
        var unmounted = false

        val report = GameDataRuntimeBridge.mount(
            root,
            mountNative = { true },
            nativeStatus = { "mounted-invalid | missing: models/gta3.img" },
            unmountNative = { unmounted = true }
        )

        assertTrue(unmounted)
        assertTrue(report.contains("native validation failed"))
    }

    @Test
    fun unmountsWhenNativeMountFails() {
        val root = completeGameData()
        var unmounted = false

        val report = GameDataRuntimeBridge.mount(
            root,
            mountNative = { false },
            nativeStatus = { "not-mounted" },
            unmountNative = { unmounted = true }
        )

        assertTrue(unmounted)
        assertTrue(report.contains("native mount failed"))
    }

    private fun completeGameData(): File {
        val root = temporaryFolder.newFolder("game-data")
        File(root, "gta_sa.exe").writeText("exe")
        File(root, "data").mkdirs()
        File(root, "data/gta.dat").writeText("dat")
        File(root, "models").mkdirs()
        File(root, "models/gta3.img").writeText("img")
        File(root, "audio").mkdirs()
        return root
    }
}
