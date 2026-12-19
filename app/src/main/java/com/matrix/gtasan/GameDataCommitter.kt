package com.matrix.gtasan

import java.io.File

/** Activates a validated import while preserving the currently installed game data. */
internal object GameDataCommitter {
    fun activate(
        staging: File,
        current: File,
        backup: File,
        rename: (File, File) -> Boolean = { source, destination -> source.renameTo(destination) },
        delete: (File) -> Boolean = { it.deleteRecursively() }
    ) {
        if (backup.exists()) {
            check(delete(backup)) { "Could not clear previous backup" }
        }

        val hadCurrent = current.exists()
        if (hadCurrent) {
            check(rename(current, backup)) { "Could not preserve current game data" }
        }

        if (!rename(staging, current)) {
            if (hadCurrent && !rename(backup, current)) {
                error("Could not activate imported game data; previous data remains in game-data.previous")
            }
            error("Could not activate imported game data; previous data was restored")
        }

        // A leftover backup is safe if cleanup fails; the new game data is already active.
        if (backup.exists()) delete(backup)
    }
}
