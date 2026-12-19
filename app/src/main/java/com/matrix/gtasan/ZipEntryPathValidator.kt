package com.matrix.gtasan

/**
 * Validates relative ZIP entry names before they are joined to the import directory.
 */
internal object ZipEntryPathValidator {
    fun normalize(entryName: String): String {
        val raw = entryName.replace('\\\\', '/')
        require(raw.isNotBlank() && !raw.startsWith('/')) {
            "ZIP contains an empty or absolute path"
        }
        val withoutTrailingSlash = if (raw.endsWith('/')) raw.dropLast(1) else raw
        val segments = withoutTrailingSlash.split('/')
        require(segments.isNotEmpty() && segments.size <= 32) {
            "ZIP path nesting is too deep"
        }
        require(segments.all { segment ->
            segment.isNotEmpty() && segment != "." && segment != ".." &&
                !segment.contains(':') && !segment.contains('\\u0000')
        }) {
            "ZIP contains an unsafe path component"
        }
        return segments.joinToString("/")
    }
}
