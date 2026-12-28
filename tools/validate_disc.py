#!/usr/bin/env python3
"""Validate the header of a raw Wii disc image and optionally hash it."""

from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path

EXPECTED_GAME_ID = "SP2E01"
HEADER_SIZE = 0x20
WII_MAGIC = bytes.fromhex("5d1c9ea3")


def validate_header(header: bytes) -> dict:
    """Return decoded fields for the first 0x20 bytes of a raw Wii disc."""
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


def inspect_image(path: Path, hash_file: bool = True) -> dict:
    """Inspect a raw ISO. Raises OSError or ValueError on unreadable input."""
    path = Path(path)
    size_bytes = path.stat().st_size
    with path.open("rb") as handle:
        header = handle.read(HEADER_SIZE)
    info = validate_header(header)
    info["path"] = str(path)
    info["size_bytes"] = size_bytes
    info["sha256"] = sha256_file(path) if hash_file else None
    info["accepted"] = bool(info["magic_ok"] and info["game_id"] == EXPECTED_GAME_ID)
    return info


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Validate a raw SP2E01 Wii disc header and print its SHA-256."
    )
    parser.add_argument("image", type=Path, help="path to a raw .iso disc image")
    parser.add_argument("--json", action="store_true", help="print JSON instead of text")
    parser.add_argument(
        "--skip-hash", action="store_true", help="do not read the whole file for SHA-256"
    )
    args = parser.parse_args(argv)

    try:
        info = inspect_image(args.image, hash_file=not args.skip_hash)
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1

    if args.json:
        print(json.dumps(info, indent=2, sort_keys=True))
    else:
        print(f"path: {info['path']}")
        print(f"game id: {info['game_id']} (expected {EXPECTED_GAME_ID})")
        print(f"disc number: {info['disc_number']}, version: {info['version']}")
        print(f"wii magic: {'ok' if info['magic_ok'] else 'missing or wrong (not a raw ISO?)'}")
        print(f"size: {info['size_bytes']} bytes")
        print(f"sha256: {info['sha256'] or 'skipped'}")
        print(f"accepted: {'yes' if info['accepted'] else 'no'}")
    return 0 if info["accepted"] else 2


if __name__ == "__main__":
    raise SystemExit(main())
