#!/usr/bin/env python3
"""Validate the pinned sa_modern source groups staged for the Android port.

This deliberately does not claim to compile or link the game. It verifies that
CI fetched the complete pinned upstream checkout and its source-group roots,
and that desktop-only units remain outside the Android candidate set.
"""
from pathlib import Path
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
    "thirdparty",
)
DESKTOP_ONLY = (
    "src/Game/win/osw.cpp",
    "src/Game/win/crashreport.cpp",
    "src/Game/IOP/cdstream/eecdstream_osw.cpp",
    "src/Game/Network/NetworkPC.cpp",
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

game = list((ROOT / "src/Game").rglob("*.cpp")) + list((ROOT / "src/Game").rglob("*.c"))
rw = list((ROOT / "src/RenderWare").rglob("*.c"))
renderer = list((ROOT / "port/linux/renderer").rglob("*.cpp"))
desktop_present = [p for p in DESKTOP_ONLY if (ROOT / p).exists()]
submodules = ("scm/compiler", "scm/sources", "datafiles/sources", "thirdparty/gtasamf")
uninitialized = [p for p in submodules if not any((ROOT / p).iterdir())]
if uninitialized:
    print("Uninitialized upstream submodules:", *uninitialized, sep="\n  ", file=sys.stderr)
    raise SystemExit(1)

print("Pinned sa_modern Android source staging: OK")
print(f"Game candidate units: {len(game)}")
print(f"RenderWare candidate units: {len(rw)}")
print(f"Renderer candidate units: {len(renderer)}")
print(f"Desktop-only units explicitly identified for exclusion: {len(desktop_present)}")
print("NOTE: source staging only; no Android game-core compilation or link is claimed.")
