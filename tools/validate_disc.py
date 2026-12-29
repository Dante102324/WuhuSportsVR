#!/usr/bin/env python3
"""Validate an extracted SP2E01 Wii disc folder and hash its system files."""

from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path

EXPECTED_GAME_ID = "SP2E01"
HEADER_SIZE = 0x20
WII_MAGIC = bytes.fromhex("5d1c9ea3")

# Files in the extracted FST layout (Dolphin "Extract Entire Disc" / wit) that
# are hashed and reported. Other files under files/ are not read by this tool.
HASHED_FILES = (
    "sys/boot.bin",
    "sys/main.dol",
    "sys/fst.bin",
    "sys/bi2.bin",
    "sys/apploader.img",
)
LAYOUT_ITEMS = ("sys/main.dol", "sys/fst.bin", "sys/bi2.bin", "sys/apploader.img", "files")


def validate_header(header: bytes) -> dict:
    """Return decoded fields for the first 0x20 bytes of a Wii boot header."""
    if len(header) < HEADER_SIZE:
        raise ValueError(f"header too short: {len(header)} bytes, need {HEADER_SIZE}")
    magic_ok = header[0x18:0x1C] == WII_MAGIC
    return {
        "game_id": header[0:6].decode("ascii", errors="replace"),
        "disc_number": header[6],
        "version": header[7],
        "magic_ok": magic_ok,
        "expected_game_id": EXPECTED_GAME_ID,
    }


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def find_extracted_root(path: Path) -> Path:
    """Find the folder holding sys/boot.bin.

    Accepts the folder itself or one immediate child folder, which covers
    extracting into a wrapper directory. Raises OSError or ValueError otherwise.
    """
    path = Path(path)
    if not path.exists():
        raise FileNotFoundError(f"no such folder: {path}")
    if not path.is_dir():
        raise ValueError(
            f"expected an extracted disc folder, got a file: {path}; "
            "extract the disc first"
        )
    if (path / "sys" / "boot.bin").is_file():
        return path

    children = sorted(path.iterdir(), key=lambda child: child.name)
    candidates = [
        child
        for child in children
        if child.is_dir() and (child / "sys" / "boot.bin").is_file()
    ]
    if len(candidates) == 1:
        return candidates[0]
    if len(candidates) > 1:
        names = ", ".join(child.name for child in candidates)
        raise ValueError(f"multiple folders with sys/boot.bin under {path}: {names}")
    raise ValueError(
        f"sys/boot.bin not found under {path}; expected an extracted Wii disc folder"
    )


def inspect_folder(path: Path, hash_file: bool = True) -> dict:
    """Inspect an extracted disc folder. Raises OSError or ValueError on bad input."""
    input_path = Path(path)
    root = find_extracted_root(input_path)
    boot_path = root / "sys" / "boot.bin"
    with boot_path.open("rb") as handle:
        header = handle.read(HEADER_SIZE)

    info = validate_header(header)
    info["input"] = str(input_path)
    info["root"] = str(root)
    info["header_source"] = "sys/boot.bin"
    info["layout"] = {
        item: (root / item).is_dir() if item == "files" else (root / item).is_file()
        for item in LAYOUT_ITEMS
    }
    if hash_file:
        info["hashes"] = {
            relative: sha256_file(root / relative)
            for relative in HASHED_FILES
            if (root / relative).is_file()
        }
    else:
        info["hashes"] = None
    info["accepted"] = bool(info["magic_ok"] and info["game_id"] == EXPECTED_GAME_ID)
    return info


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description=(
            "Validate an extracted SP2E01 Wii disc folder (sys/boot.bin header) "
            "and print hashes of its system files."
        )
    )
    parser.add_argument(
        "folder",
        type=Path,
        help="path to the extracted disc folder (contains sys/boot.bin)",
    )
    parser.add_argument("--json", action="store_true", help="print JSON instead of text")
    parser.add_argument(
        "--skip-hash", action="store_true", help="do not hash the system files"
    )
    args = parser.parse_args(argv)

    try:
        info = inspect_folder(args.folder, hash_file=not args.skip_hash)
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1

    if args.json:
        print(json.dumps(info, indent=2, sort_keys=True))
    else:
        print(f"input: {info['input']}")
        print(f"root: {info['root']}")
        print(f"header source: {info['header_source']}")
        print(f"game id: {info['game_id']} (expected {EXPECTED_GAME_ID})")
        print(f"disc number: {info['disc_number']}, version: {info['version']}")
        print(f"wii magic: {'ok' if info['magic_ok'] else 'missing or wrong'}")
        for item, present in info["layout"].items():
            print(f"layout {item}: {'present' if present else 'missing'}")
        if info["hashes"] is None:
            print("hashes: skipped")
        else:
            for relative, digest in info["hashes"].items():
                print(f"sha256 {relative}: {digest}")
        print(f"accepted: {'yes' if info['accepted'] else 'no'}")
    return 0 if info["accepted"] else 2


if __name__ == "__main__":
    raise SystemExit(main())
