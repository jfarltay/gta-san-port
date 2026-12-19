# Mod support plan

Mod loading is not enabled yet.

- Keep mods separate from base game data.
- Require manifests with target game revision, architecture, dependencies and checksums.
- Support per-mod enable/disable and recovery.
- Desktop ASI/CLEO binaries are not automatically compatible with Android; APIs and binaries must be ported or rebuilt for ARM64.
- Do not bundle unlicensed game assets or third-party plugins.
