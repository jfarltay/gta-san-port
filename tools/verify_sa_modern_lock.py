#!/usr/bin/env python3
"""Validate the reviewed sa_modern source lock without downloading or executing code."""

from __future__ import annotations

import argparse
import configparser
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_LOCK = ROOT / "config" / "sa_modern.lock"
EXPECTED = {
    "scm/compiler": "https://github.com/Almamu/sa_script_compiler.git",
    "scm/sources": "https://github.com/Almamu/sa_scm_sources.git",
    "datafiles/sources": "https://github.com/Almamu/sa_data_files.git",
    "thirdparty/gtasamf": "https://github.com/Almamu/gtasa-multiplatform-modding.git",
}
HEX40 = re.compile(r"^[0-9a-f]{40}$")


def load_lock(path: Path = DEFAULT_LOCK) -> tuple[str, dict[str, tuple[str, str]]]:
    parser = configparser.ConfigParser(interpolation=None)
    if not parser.read(path, encoding="utf-8"):
        raise ValueError(f"Cannot read lock file: {path}")

    if parser.get("DEFAULT", "upstream_repository", fallback="") != "https://github.com/Almamu/sa_modern":
        raise ValueError("Unexpected or missing upstream_repository")
    upstream_commit = parser.get("DEFAULT", "upstream_commit", fallback="")
    if not HEX40.fullmatch(upstream_commit):
        raise ValueError("upstream_commit must be a 40-character lowercase Git SHA")
    if parser.get("DEFAULT", "license", fallback="") != "GPL-3.0":
        raise ValueError("Expected upstream license GPL-3.0")

    pins: dict[str, tuple[str, str]] = {}
    for subpath, expected_url in EXPECTED.items():
        section = f"submodule.{subpath}"
        if not parser.has_section(section):
            raise ValueError(f"Missing [{section}]")
        url = parser.get(section, "url", fallback="")
        commit = parser.get(section, "commit", fallback="")
        if url != expected_url:
            raise ValueError(f"{subpath}: unexpected URL {url!r}")
        if not HEX40.fullmatch(commit):
            raise ValueError(f"{subpath}: commit must be a 40-character lowercase Git SHA")
        pins[subpath] = (url, commit)

    return upstream_commit, pins


def git(checkout: Path, *args: str) -> str:
    result = subprocess.run(
        ["git", "-C", str(checkout), *args],
        check=True,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    return result.stdout.strip()


def verify_checkout(checkout: Path, upstream_commit: str, pins: dict[str, tuple[str, str]]) -> None:
    actual_commit = git(checkout, "rev-parse", "HEAD")
    if actual_commit != upstream_commit:
        raise ValueError(f"Upstream checkout is {actual_commit}, expected {upstream_commit}")

    for subpath, (expected_url, expected_commit) in pins.items():
        entry = git(checkout, "ls-tree", "HEAD", "--", subpath)
        fields = entry.split()
        if len(fields) < 4 or fields[0] != "160000" or fields[1] != "commit":
            raise ValueError(f"{subpath}: missing gitlink in upstream checkout")
        if fields[2] != expected_commit:
            raise ValueError(f"{subpath}: gitlink is {fields[2]}, expected {expected_commit}")

        section = git(checkout, "config", "-f", ".gitmodules", "--get-regexp",
                      r"^submodule\..*\.path$")
        path_to_name = {}
        for line in section.splitlines():
            name, value = line.split(None, 1)
            path_to_name[value.strip()] = name.removeprefix("submodule.").removesuffix(".path")
        name = path_to_name.get(subpath)
        if not name:
            raise ValueError(f"{subpath}: missing .gitmodules path entry")
        url = git(checkout, "config", "-f", ".gitmodules", "--get", f"submodule.{name}.url")
        if url != expected_url:
            raise ValueError(f"{subpath}: .gitmodules URL is {url}, expected {expected_url}")

        submodule_dir = checkout / subpath
        # A recursive checkout must materialize every pinned submodule. Do not
        # silently accept an empty directory or a missing worktree.
        if not submodule_dir.is_dir():
            raise ValueError(f"{subpath}: submodule worktree is missing")
        try:
            actual_submodule = git(submodule_dir, "rev-parse", "HEAD")
        except subprocess.CalledProcessError as error:
            raise ValueError(f"{subpath}: submodule is not initialized") from error
        if actual_submodule != expected_commit:
            raise ValueError(
                f"{subpath}: checked-out commit is {actual_submodule}, expected {expected_commit}"
            )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lock", type=Path, default=DEFAULT_LOCK)
    parser.add_argument("--checkout", type=Path,
                        help="optional local sa_modern checkout to verify against the recorded pins")
    args = parser.parse_args()

    try:
        upstream_commit, pins = load_lock(args.lock)
        if args.checkout:
            verify_checkout(args.checkout.resolve(), upstream_commit, pins)
            print(f"Verified sa_modern checkout {upstream_commit} and {len(pins)} submodule pins.")
        else:
            print(f"Lock valid: sa_modern {upstream_commit}; {len(pins)} exact submodule pins.")
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"sa_modern lock verification failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
