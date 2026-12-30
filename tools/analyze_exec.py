#!/usr/bin/env python3
"""Analyse an SP2E01 game executable (DOL file).

Prints and writes: hashes, entry point, section table, an own function map
(made with the pinned dtk split; game-derived output stays in the gitignored
local folder) and scene/object string references read from the executable.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import struct
import subprocess
import sys
import zlib
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
DOL_HEADER_SIZE = 0xE4
TEXT_SECTIONS = 7
DATA_SECTIONS = 11
DTK_VERSION = "1.9.1"
DTK_RELATIVE = Path(".tools/setup/dtk") / DTK_VERSION / "dtk-windows-x86_64.exe"
DEFAULT_OUT_RELATIVE = Path("local") / "analysis"

MIN_STRING_LEN = 4
STRING_RE = re.compile(rb"[\x20-\x7e]{%d,}" % MIN_STRING_LEN)
SCENE_DIR_RE = re.compile(r"^([A-Za-z][A-Za-z0-9_]*Scene)/$")
ASM_FN_RE = re.compile(
    r"^# \.(\w+):0x[0-9A-Fa-f]+ \| (0x[0-9A-Fa-f]+) \| size: (0x[0-9A-Fa-f]+)\n"
    r"\.fn (\w+), (\w+)",
    re.MULTILINE,
)
ARCHIVE_SUFFIXES = (".carc", ".arc")


def parse_dol(data: bytes) -> dict:
    """Decode the DOL header: sections, BSS and entry point."""
    if len(data) < DOL_HEADER_SIZE:
        raise ValueError(
            f"DOL too short: {len(data)} bytes, need at least {DOL_HEADER_SIZE}"
        )

    def u32s(offset: int, count: int) -> tuple[int, ...]:
        return struct.unpack_from(f">{count}I", data, offset)

    text_offsets = u32s(0x00, TEXT_SECTIONS)
    data_offsets = u32s(0x1C, DATA_SECTIONS)
    text_addresses = u32s(0x48, TEXT_SECTIONS)
    data_addresses = u32s(0x64, DATA_SECTIONS)
    text_sizes = u32s(0x90, TEXT_SECTIONS)
    data_sizes = u32s(0xAC, DATA_SECTIONS)
    bss_address, bss_size, entry_point = struct.unpack_from(">3I", data, 0xD8)

    sections = []
    for kind, offsets, addresses, sizes in (
        ("text", text_offsets, text_addresses, text_sizes),
        ("data", data_offsets, data_addresses, data_sizes),
    ):
        for index, (offset, address, size) in enumerate(zip(offsets, addresses, sizes)):
            if size == 0 and address == 0:
                continue
            in_file = offset != 0
            if in_file and offset + size > len(data):
                raise ValueError(
                    f"{kind}{index} section exceeds file size: "
                    f"offset {offset:#x} + size {size:#x} > {len(data):#x}"
                )
            sections.append(
                {
                    "name": f"{kind}{index}",
                    "kind": kind,
                    "index": index,
                    "address": address,
                    "size": size,
                    "file_offset": offset,
                    "in_file": in_file,
                }
            )
    return {
        "entry_point": entry_point,
        "bss_address": bss_address,
        "bss_size": bss_size,
        "sections": sections,
    }


def hash_info(data: bytes) -> dict:
    return {
        "sha256": hashlib.sha256(data).hexdigest(),
        "sha1": hashlib.sha1(data).hexdigest(),
        "md5": hashlib.md5(data).hexdigest(),
        "crc32": f"{zlib.crc32(data) & 0xFFFFFFFF:08x}",
    }


def extract_strings(data: bytes) -> list[str]:
    """Printable ASCII runs of at least MIN_STRING_LEN bytes, in file order."""
    return [match.group().decode("ascii") for match in STRING_RE.finditer(data)]


def find_scenes(strings: list[str], files_root: Path | None = None) -> dict:
    """Scene folder names that the executable refers to.

    With files_root (the extracted disc files/ folder), the candidate names are
    the folders whose name contains 'Scene'; without it, names are guessed from
    strings of the form '<Name>Scene/'.
    """
    string_set = set(strings)
    if files_root is not None:
        candidates = {
            path.name
            for path in files_root.rglob("*")
            if path.is_dir() and "Scene" in path.name
        }
    else:
        candidates = {
            match.group(1)
            for value in string_set
            if (match := SCENE_DIR_RE.match(value))
        }
    present = sorted(
        name
        for name in candidates
        if any(name in value for value in string_set)
    )
    refs = sorted(
        value
        for value in string_set
        if any(value == f"{name}/" or value.startswith(f"{name}/") for name in present)
    )
    return {"scene_names": present, "scene_refs": refs}


def find_objects(strings: list[str]) -> dict:
    """Model (.brres) and archive (.carc/.arc) file references in strings."""
    models = set()
    archives = set()
    for value in strings:
        if len(value) >= 200 or "%" in value or "\\" in value:
            continue
        lower = value.lower()
        if lower.endswith(".brres"):
            models.add(value)
        elif lower.endswith(ARCHIVE_SUFFIXES) and not value.startswith(("$", "/")):
            archives.add(value)
    return {"model_refs": sorted(models), "archive_refs": sorted(archives)}


def parse_dtk_asm(asm_dir: Path) -> dict:
    """Read dtk split assembly for function starts and gaps."""
    named: list[tuple[int, int, str]] = []
    counts = {"gap": 0, "pad": 0, "other": 0}
    files = sorted(asm_dir.glob("*.s"))
    for path in files:
        text = path.read_text(encoding="utf-8", errors="replace")
        for match in ASM_FN_RE.finditer(text):
            section, address_hex, size_hex, symbol, _visibility = match.groups()
            size = int(size_hex, 16)
            if symbol.startswith("fn_"):
                named.append((int(address_hex, 16), size, section))
            elif symbol.startswith("gap_"):
                counts["gap"] += 1
            elif symbol.startswith("pad_"):
                counts["pad"] += 1
            else:
                counts["other"] += 1
    named.sort()
    return {"functions": named, "counts": counts, "asm_files": len(files)}


def build_function_map(dol_path: Path, out_dir: Path, dtk: Path) -> dict:
    """Run dtk dol split in the output folder and parse its '.fn fn_' labels."""
    data = dol_path.read_bytes()
    work_dir = out_dir / "dtk"
    if work_dir.exists():
        shutil.rmtree(work_dir)
    work_dir.mkdir(parents=True)
    shutil.copyfile(dol_path, work_dir / dol_path.name)
    config = work_dir / "config.yml"
    config.write_text(
        f"object: {dol_path.name}\nhash: {hashlib.sha1(data).hexdigest()}\n",
        encoding="utf-8",
    )
    split_dir = work_dir / "split"
    command = [str(dtk), "dol", "split", "-j", "4", "config.yml", "split"]
    result = subprocess.run(
        command,
        cwd=work_dir,
        capture_output=True,
        text=True,
        check=False,
    )
    if result.returncode != 0 or not (split_dir / "asm").is_dir():
        tail = (result.stdout + result.stderr).strip().splitlines()[-5:]
        raise RuntimeError(
            f"dtk dol split failed (exit {result.returncode}): " + " | ".join(tail)
        )
    parsed = parse_dtk_asm(split_dir / "asm")
    functions = parsed["functions"]
    map_path = out_dir / "functions.tsv"
    with map_path.open("w", encoding="utf-8", newline="\n") as handle:
        handle.write("address\taddress_hex\tsize\tsize_hex\tsection\n")
        for address, size, section in functions:
            handle.write(f"{address}\t{address:#010x}\t{size}\t{size:#x}\t{section}\n")
    shutil.rmtree(work_dir)
    sizes = [size for _, size, _ in functions]
    return {
        "method": f"dtk {DTK_VERSION} dol split, parsed .fn labels",
        "map_file": map_path.name,
        "named_functions": len(functions),
        "gap_symbols": parsed["counts"]["gap"],
        "pad_symbols": parsed["counts"]["pad"],
        "other_symbols": parsed["counts"]["other"],
        "split_asm_files": parsed["asm_files"],
        "covered_bytes": sum(sizes),
        "max_function_size": max(sizes) if sizes else 0,
        "largest_functions": [
            {"address": address, "size": size}
            for address, size, _ in sorted(functions, key=lambda item: -item[1])[:8]
        ],
    }


def analyse(dol_path: Path, files_root: Path | None, out_dir: Path, dtk: Path | None) -> dict:
    data = dol_path.read_bytes()
    header = parse_dol(data)
    strings = extract_strings(data)
    scenes = find_scenes(strings, files_root)
    objects = find_objects(strings)
    summary = {
        "schema": 1,
        "file": str(dol_path),
        "size_bytes": len(data),
        "hashes": hash_info(data),
        "entry_point": header["entry_point"],
        "bss": {"address": header["bss_address"], "size": header["bss_size"]},
        "sections": header["sections"],
        "scenes": {
            "files_root": str(files_root) if files_root is not None else None,
            "scene_names": scenes["scene_names"],
            "scene_refs": scenes["scene_refs"],
            "model_ref_count": len(objects["model_refs"]),
            "archive_ref_count": len(objects["archive_refs"]),
        },
        "function_map": None,
    }
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "scenes.txt").write_text(
        "\n".join(scenes["scene_names"]) + ("\n" if scenes["scene_names"] else ""),
        encoding="utf-8",
        newline="\n",
    )
    with (out_dir / "object_refs.txt").open("w", encoding="utf-8", newline="\n") as handle:
        for value in objects["model_refs"]:
            handle.write(f"model\t{value}\n")
        for value in objects["archive_refs"]:
            handle.write(f"archive\t{value}\n")
    if dtk is not None:
        summary["function_map"] = build_function_map(dol_path, out_dir, dtk)
    else:
        summary["function_map"] = {"skipped": "dtk executable not found"}
    (out_dir / "summary.json").write_text(
        json.dumps(summary, indent=2, sort_keys=True) + "\n", encoding="utf-8", newline="\n"
    )
    return summary


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description=(
            "Analyse an SP2E01 game DOL: hashes, entry point, sections, own "
            "function map (dtk) and scene/object string references."
        )
    )
    parser.add_argument("dol", type=Path, help="path to the game .dol file")
    parser.add_argument(
        "--files-root",
        type=Path,
        default=None,
        help="extracted disc files/ folder, used to name scene folders to look for",
    )
    parser.add_argument(
        "--out",
        type=Path,
        default=None,
        help="output folder (default: local/analysis/<dol name without extension>)",
    )
    parser.add_argument(
        "--dtk",
        type=Path,
        default=None,
        help=f"dtk executable (default: pinned {DTK_RELATIVE.as_posix()} if it exists)",
    )
    parser.add_argument(
        "--no-functions",
        action="store_true",
        help="skip the dtk function map",
    )
    args = parser.parse_args(argv)

    if not args.dol.is_file():
        print(f"error: no such DOL file: {args.dol}", file=sys.stderr)
        return 1
    if args.files_root is not None and not args.files_root.is_dir():
        print(f"error: no such files folder: {args.files_root}", file=sys.stderr)
        return 1
    out_dir = args.out if args.out is not None else DEFAULT_OUT_RELATIVE / args.dol.stem
    dtk: Path | None = None
    if not args.no_functions:
        candidate = args.dtk if args.dtk is not None else REPO_ROOT / DTK_RELATIVE
        if candidate.is_file():
            dtk = candidate
        elif args.dtk is not None:
            print(f"error: no such dtk executable: {args.dtk}", file=sys.stderr)
            return 1

    try:
        summary = analyse(args.dol, args.files_root, out_dir, dtk)
    except (OSError, ValueError, RuntimeError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1

    print(f"file: {summary['file']} ({summary['size_bytes']} bytes)")
    for algorithm, digest in summary["hashes"].items():
        print(f"{algorithm}: {digest}")
    print(f"entry point: {summary['entry_point']:#010x}")
    print(
        f"bss: {summary['bss']['address']:#010x} size {summary['bss']['size']:#x}"
    )
    for section in summary["sections"]:
        where = (
            f"file {section['file_offset']:#x}" if section["in_file"] else "no file data"
        )
        print(
            f"section {section['name']}: address {section['address']:#010x} "
            f"size {section['size']:#x} ({where})"
        )
    functions = summary["function_map"]
    if "skipped" in functions:
        print(f"function map: skipped ({functions['skipped']})")
    else:
        print(
            f"function map: {functions['named_functions']} named functions, "
            f"{functions['gap_symbols']} gaps, {functions['pad_symbols']} pads, "
            f"{functions['other_symbols']} other; {functions['covered_bytes']:#x} "
            f"bytes covered; largest {functions['max_function_size']:#x}; "
            f"map in {out_dir / functions['map_file']}"
        )
    scenes = summary["scenes"]
    print(
        f"scenes: {len(scenes['scene_names'])} found: "
        + (", ".join(scenes["scene_names"]) or "(none)")
    )
    print(f"scene refs: {len(scenes['scene_refs'])}")
    print(
        f"object refs: {scenes['model_ref_count']} models, "
        f"{scenes['archive_ref_count']} archives; lists in {out_dir}"
    )
    print(f"output: {out_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
