package com.matrix.gtasan

import org.junit.Assert.assertEquals
import org.junit.Assert.fail
import org.junit.Test

class ZipEntryPathValidatorTest {
    @Test
    fun acceptsNormalRelativePath() {
        assertEquals("models/gta3.img", ZipEntryPathValidator.normalize("models/gta3.img"))
    }

    @Test
    fun normalizesWindowsSeparators() {
        assertEquals("audio/streams", ZipEntryPathValidator.normalize("audio\\\\streams"))
    }

    @Test
    fun acceptsDirectoryEntryWithTrailingSlash() {
        assertEquals("data", ZipEntryPathValidator.normalize("data/"))
    }

    @Test
    fun rejectsTraversalAndAbsolutePaths() {
        assertRejected("../outside", "/absolute/file", "data/../../outside")
    }

    @Test
    fun rejectsEmptyDotAndDriveComponents() {
        assertRejected("data//file", "./file", "C:/game/file", "file:stream")
    }

    @Test
    fun rejectsWindowsTraversalAndAbsolutePaths() {
        assertRejected("..\\outside", "\\\\absolute\\\\file")
    }

    @Test
    fun acceptsMaximumSupportedNesting() {
        val depth32 = (1..32).joinToString("/") { "d$it" }
        assertEquals(depth32, ZipEntryPathValidator.normalize(depth32))
    }

    @Test
    fun rejectsExcessiveNesting() {
        val tooDeep = (1..33).joinToString("/") { "d$it" }
        assertRejected(tooDeep)
    }

    private fun assertRejected(vararg paths: String) {
        paths.forEach { path ->
            try {
                ZipEntryPathValidator.normalize(path)
                fail("Expected path to be rejected: $path")
            } catch (_: IllegalArgumentException) {
                // Expected.
            }
        }
    }
}
