#!/usr/bin/env python3
"""Validate the pinned sa_modern checkout and all required Git submodules.

This is a source-staging check only. It does not claim that the GTA game core
has been compiled, linked, or made playable on Android.
"""
from pathlib import Path
import subprocess
import sys

ROOT = Path(sys.argv[1] if len(sys.argv) > 1 else "sa_modern")
REQUIRED_DIRS = (
    "src/Game",
    "src/RenderWare",
    "src/RenderWare/include",
    "port/linux/renderer/RWMBR",
    "port/linux/renderer/glue",
    "port/linux/renderer/pipes",
    "scm/compiler",
    "scm/sources",
    "datafiles/sources",
    "thirdparty/gtasamf",
)
SUBMODULES = (
    "scm/compiler",
    "scm/sources",
    "datafiles/sources",
    "thirdparty/gtasamf",
)
DESKTOP_ONLY = (
    "src/Game/win/osw.cpp",
    "src/Game/win/crashreport.cpp",
    "src/Game/IOP/cdstream/eecdstream_osw.cpp",
    "src/Game/Network/NetworkPC.cpp",
    "src/Game/Audio/AEUserRadioTrackManager.cpp",
    "src/Game/Pipes/MBR/CustomPipelinesCommon.cpp",
    "src/Game/RwStuff/d3d9raster.c",
    "src/Game/RwStuff/d3d9texdic.c",
    "src/Game/RwStuff/TexturePool.cpp",
    "src/RenderWare/driver/common/cpuext.c",
    "src/RenderWare/driver/common/ssematml.c",
)

missing = [p for p in REQUIRED_DIRS if not (ROOT / p).is_dir()]
if missing:
    print("Missing upstream source groups:", *missing, sep="\n  ", file=sys.stderr)
    raise SystemExit(1)

for path in SUBMODULES:
    if not any((ROOT / path).iterdir()):
        print(f"Uninitialized or empty submodule: {path}", file=sys.stderr)
        raise SystemExit(1)

try:
    status = subprocess.run(
        ["git", "-C", str(ROOT), "submodule", "status", "--recursive"],
        check=True, capture_output=True, text=True,
    ).stdout.splitlines()
except (OSError, subprocess.CalledProcessError) as exc:
    print(f"Could not verify Git submodule revisions: {exc}", file=sys.stderr)
    raise SystemExit(1)

bad = [line for line in status if line and line[0] in "-+U"]
reported = {line[1:].split()[1] for line in status if line and len(line) > 1 and len(line[1:].split()) > 1}
not_reported = [path for path in SUBMODULES if path not in reported]
if bad or not_reported:
    if bad:
        print("Submodules are missing, conflicted, or not at recorded gitlink revisions:",
              *bad, sep="\n  ", file=sys.stderr)
    if not_reported:
        print("Required submodules absent from git submodule status:",
              *not_reported, sep="\n  ", file=sys.stderr)
    raise SystemExit(1)

game = list((ROOT / "src/Game").rglob("*.cpp")) + list((ROOT / "src/Game").rglob("*.c"))
rw = list((ROOT / "src/RenderWare").rglob("*.c"))
renderer = list((ROOT / "port/linux/renderer").rglob("*.cpp"))
desktop_present = [p for p in DESKTOP_ONLY if (ROOT / p).exists()]

print("Pinned sa_modern Android source staging: OK")
print("Required Git submodules: initialized at recorded revisions")
for line in status:
    if line:
        print(f"SUBMODULE {line.strip()}")
print(f"Game candidate units: {len(game)}")
print(f"RenderWare candidate units: {len(rw)}")
print(f"Renderer candidate units: {len(renderer)}")
print(f"Desktop/platform-specific units identified for exclusion or replacement: {len(desktop_present)}")
print("NOTE: source staging only; no Android game-core compilation or link is claimed.")
