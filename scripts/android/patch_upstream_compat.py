#!/usr/bin/env python3
"""Apply narrowly-scoped Android compatibility fixes to the pinned sa_modern source."""
from pathlib import Path

ROOT = Path("sa_modern")


def replace_once_or_verify(path: Path, old: str, new: str, label: str) -> None:
    source = path.read_text(encoding="utf-8")
    count = source.count(old)
    if count > 0:
        source = source.replace(old, new)
        path.write_text(source, encoding="utf-8")
    elif new not in source:
        raise SystemExit(f"{label}: expected the old or already-patched expression in {path}")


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

# POSIX math headers declare gamma(double). Rename the game's CGamma object.
edits = {
    "src/Game/win/osw.h": [("extern CGamma gamma;", "extern CGamma gtasaGameGamma;")],
    "src/Game/win/osw.cpp": [
        ("CGamma gamma;", "CGamma gtasaGameGamma;"),
        ("gamma.setGamma(", "gtasaGameGamma.setGamma("),
        ("gamma.init();", "gtasaGameGamma.init();"),
    ],
    "src/Game/FrontEnd/Frontend.cpp": [("gamma.setGamma(", "gtasaGameGamma.setGamma(")],
    "src/Game/FrontEnd/Frontend_PC.cpp": [("gamma.setGamma(", "gtasaGameGamma.setGamma(")],
}
for relative, pairs in edits.items():
    path = ROOT / relative
    for old, new in pairs:
        replace_once_or_verify(path, old, new, "CGamma symbol rename")
    result = path.read_text(encoding="utf-8")
    if any(token in result for token in ("extern CGamma gamma;", "CGamma gamma;", "gamma.setGamma(", "gamma.init();")):
        raise SystemExit(f"Old CGamma global identifier remains in {path}")

filemgr = ROOT / "src/Game/Core/FileMgr.cpp"
old_open = """s_native CFileMgr::OpenFile(const char *pFilename, const char *pReadString)
{
    return FILE_HANDLE(fopen(pFilename, pReadString));
}"""
new_open = """s_native CFileMgr::OpenFile(const char *pFilename, const char *pReadString)
{
    FILE *fp = fopen(pFilename, pReadString);
    if (fp == NULL)
    {
        fprintf(stderr, "[GTASAN_FILE] OpenFile failed: %s (mode=%s)\\n",
                pFilename ? pFilename : "(null)", pReadString ? pReadString : "(null)");
        return -1;
    }
    return FILE_HANDLE(fp);
}"""
replace_once_or_verify(filemgr, old_open, new_open, "CFileMgr::OpenFile null-handle fix")

old_seek = """bool CFileMgr::Seek(s_native id, int32 offset, int32 origin)
{
    return fseek(HANDLE_FILE(id), offset, origin);
}"""
new_seek = """bool CFileMgr::Seek(s_native id, int32 offset, int32 origin)
{
    if (id <= 0)
    {
        fprintf(stderr, "[GTASAN_FILE] Seek rejected invalid file handle: %d\\n", (int)id);
        return false;
    }
    return fseek(HANDLE_FILE(id), offset, origin) == 0;
}"""
replace_once_or_verify(filemgr, old_seek, new_seek, "CFileMgr::Seek null-handle guard")

# Latest device tombstone: SIGSEGV in fgets from CFileMgr::ReadLine, called
# by InitShaderCache -> InitializeShaderCloset during PortRendererOpen.
# An absent optional shader-cache file is now a clean cache miss, not a crash.
old_readline = """bool CFileMgr::ReadLine(s_native id, char *pLine, int32 maxLen)
{
    return fgets(pLine, maxLen, HANDLE_FILE(id));
}"""
new_readline = """bool CFileMgr::ReadLine(s_native id, char *pLine, int32 maxLen)
{
    if (id <= 0 || pLine == NULL || maxLen <= 0)
    {
        fprintf(stderr, "[GTASAN_FILE] ReadLine rejected invalid input (handle=%d, buffer=%p, size=%d)\\n",
                (int)id, (void *)pLine, (int)maxLen);
        return false;
    }
    return fgets(pLine, maxLen, HANDLE_FILE(id)) != NULL;
}"""
replace_once_or_verify(filemgr, old_readline, new_readline, "CFileMgr::ReadLine shader-cache crash guard")

old_close = """int32 CFileMgr::CloseFile(s_native id)
{
    return fclose(HANDLE_FILE(id));
}"""
new_close = """int32 CFileMgr::CloseFile(s_native id)
{
    if (id <= 0)
        return -1;
    return fclose(HANDLE_FILE(id));
}"""
replace_once_or_verify(filemgr, old_close, new_close, "CFileMgr::CloseFile invalid-handle guard")

source = filemgr.read_text(encoding="utf-8")
for required in ("return -1;", "if (id <= 0)", "ReadLine rejected invalid input", "return fgets(pLine, maxLen, HANDLE_FILE(id)) != NULL;"):
    if required not in source:
        raise SystemExit(f"FileMgr.cpp verification failed: missing {required}")
print("Android compatibility and CFileMgr invalid-handle guards applied and verified.")
