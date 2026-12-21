#!/usr/bin/env python3
"""Apply narrowly-scoped Android compatibility fixes to the pinned sa_modern source."""
from pathlib import Path

ROOT = Path("sa_modern")


def replace_once_or_verify(path: Path, old: str, new: str, label: str) -> None:
    source = path.read_text(encoding="utf-8")
    count = source.count(old)
    if count == 1:
        source = source.replace(old, new, 1)
        path.write_text(source, encoding="utf-8")
    elif count != 0 or new not in source:
        raise SystemExit(f"{label}: expected one old expression or an already-patched expression in {path}")


# POSIX Android provides strcasecmp() through strings.h. The upstream Windows
# compatibility macro had the direction reversed, causing Android to call
# the unavailable Microsoft-only stricmp().
general = ROOT / "src/Game/Core/General.h"
source = general.read_text(encoding="utf-8")
replace_once_or_verify(general, "#define strcasecmp stricmp", "#define stricmp strcasecmp", "CRT string alias")
source = general.read_text(encoding="utf-8")
if "#include <strings.h>" not in source:
    anchor = "#include <string.h>"
    if source.count(anchor) != 1:
        raise SystemExit("General.h: expected exactly one <string.h> include")
    source = source.replace(anchor, anchor + "\n#include <strings.h>", 1)
    general.write_text(source, encoding="utf-8")
if "#define stricmp strcasecmp" not in general.read_text(encoding="utf-8") or "#include <strings.h>" not in general.read_text(encoding="utf-8"):
    raise SystemExit("General.h Android POSIX string compatibility verification failed")

# POSIX math headers declare gamma(double). Rename the game's CGamma object,
# not the standard-library math function.
edits = {
    "src/Game/win/osw.h": [
        ("extern CGamma gamma;", "extern CGamma gtasaGameGamma;"),
    ],
    "src/Game/win/osw.cpp": [
        ("CGamma gamma;", "CGamma gtasaGameGamma;"),
        ("gamma.setGamma(", "gtasaGameGamma.setGamma("),
        ("gamma.init();", "gtasaGameGamma.init();"),
    ],
    "src/Game/FrontEnd/Frontend.cpp": [
        ("gamma.setGamma(", "gtasaGameGamma.setGamma("),
    ],
    "src/Game/FrontEnd/Frontend_PC.cpp": [
        ("gamma.setGamma(", "gtasaGameGamma.setGamma("),
    ],
}
for relative, pairs in edits.items():
    path = ROOT / relative
    for old, new in pairs:
        replace_once_or_verify(path, old, new, "CGamma symbol rename")
    result = path.read_text(encoding="utf-8")
    if any(token in result for token in ("extern CGamma gamma;", "CGamma gamma;", "gamma.setGamma(", "gamma.init();")):
        raise SystemExit(f"Old CGamma global identifier remains in {path}")

print("Android upstream compatibility patches applied and verified.")
