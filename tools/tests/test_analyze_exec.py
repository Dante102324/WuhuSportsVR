from __future__ import annotations

import json
import struct
import tempfile
import unittest
from pathlib import Path

from tools import analyze_exec


def make_dol(
    entry: int = 0x80006310,
    text: bytes = b"\x60\x00\x00\x00\x4e\x80\x00\x00",
    data: bytes = b"hello\x00",
    bss_size: int = 0x100,
) -> bytes:
    """Build a minimal DOL with text0, data0 and a BSS region."""
    header = bytearray(analyze_exec.DOL_HEADER_SIZE)
    offsets = [0] * 18
    addresses = [0] * 18
    sizes = [0] * 18
    offsets[0] = 0x100
    addresses[0] = 0x80004000
    sizes[0] = len(text)
    offsets[7] = 0x100 + len(text)
    addresses[7] = 0x80005000
    sizes[7] = len(data)
    struct.pack_into(">18I", header, 0x00, *offsets)
    struct.pack_into(">18I", header, 0x48, *addresses)
    struct.pack_into(">18I", header, 0x90, *sizes)
    struct.pack_into(">3I", header, 0xD8, 0x80006000, bss_size, entry)
    body = bytes(header)
    body += b"\x00" * (0x100 - len(body)) + text + data
    return body


class ParseDolTests(unittest.TestCase):
    def test_sections_bss_and_entry(self) -> None:
        dol = make_dol(text=b"ABCD", data=b"EFGH", bss_size=0x40)
        info = analyze_exec.parse_dol(dol)
        self.assertEqual(info["entry_point"], 0x80006310)
        self.assertEqual(info["bss_address"], 0x80006000)
        self.assertEqual(info["bss_size"], 0x40)
        by_name = {section["name"]: section for section in info["sections"]}
        self.assertEqual(by_name["text0"]["address"], 0x80004000)
        self.assertEqual(by_name["text0"]["size"], 4)
        self.assertEqual(by_name["text0"]["file_offset"], 0x100)
        self.assertTrue(by_name["text0"]["in_file"])
        self.assertEqual(by_name["data0"]["address"], 0x80005000)
        self.assertEqual(by_name["data0"]["file_offset"], 0x104)

    def test_section_without_file_data(self) -> None:
        header = bytearray(analyze_exec.DOL_HEADER_SIZE)
        # text0: 0x10 bytes at 0x80004000, no file offset (BSS-like)
        struct.pack_into(">7I", header, 0x90, 0x10, 0, 0, 0, 0, 0, 0)
        struct.pack_into(">7I", header, 0x48, 0x80004000, 0, 0, 0, 0, 0, 0)
        # data3: 0x20 bytes at 0x80007000, no file offset
        struct.pack_into(">11I", header, 0xAC, 0, 0, 0, 0x20, 0, 0, 0, 0, 0, 0, 0)
        struct.pack_into(">11I", header, 0x64, 0, 0, 0, 0x80007000, 0, 0, 0, 0, 0, 0, 0)
        info = analyze_exec.parse_dol(bytes(header))
        by_name = {section["name"]: section for section in info["sections"]}
        self.assertFalse(by_name["text0"]["in_file"])
        self.assertEqual(by_name["data3"]["address"], 0x80007000)
        self.assertFalse(by_name["data3"]["in_file"])

    def test_too_short(self) -> None:
        with self.assertRaises(ValueError):
            analyze_exec.parse_dol(b"\x00" * 10)

    def test_hashes(self) -> None:
        hashes = analyze_exec.hash_info(b"abc")
        self.assertEqual(
            hashes["sha256"],
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
        )
        self.assertEqual(hashes["sha1"], "a9993e364706816aba3e25717850c26c9cd0d89d")
        self.assertEqual(len(hashes["crc32"]), 8)


class StringTests(unittest.TestCase):
    def test_extract_strings_min_length(self) -> None:
        data = b"\x00abc\x00abcd\x00a b\x01hello world\x00"
        self.assertEqual(analyze_exec.extract_strings(data), ["abcd", "hello world"])

    def test_find_scenes_with_files_root(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "RPBowScene").mkdir()
            (root / "BwlScene").mkdir()
            (root / "SeqScene1").mkdir()
            (root / "NotInExec").mkdir()
            (root / "RPCommon").mkdir()
            strings = [
                "RPBowScene/",
                "root ( RPBowScene )",
                "BwlScene",
                "SeqScene1/",
                "RPCommon/",
                "scene",
            ]
            scenes = analyze_exec.find_scenes(strings, root)
        self.assertEqual(scenes["scene_names"], ["BwlScene", "RPBowScene", "SeqScene1"])
        self.assertEqual(scenes["scene_refs"], ["RPBowScene/", "SeqScene1/"])

    def test_find_scenes_without_files_root(self) -> None:
        scenes = analyze_exec.find_scenes(["ArcScene/", "not a scene", "RootScene"])
        self.assertEqual(scenes["scene_names"], ["ArcScene"])
        self.assertEqual(scenes["scene_refs"], ["ArcScene/"])

    def test_find_objects(self) -> None:
        strings = [
            "G3D/sun.brres",
            "IslandLowObj/G3D/WS2_common_fld_plate.brres",
            "MapObj.carc",
            "HomeMenu/homeBtn.arc",
            "%s.arc",
            "/HomeMenu/SpeakerSe.arc",
            "SUN.brres",
            "toolong" + "x" * 200 + ".brres",
        ]
        objects = analyze_exec.find_objects(strings)
        self.assertEqual(
            objects["model_refs"],
            ["G3D/sun.brres", "IslandLowObj/G3D/WS2_common_fld_plate.brres", "SUN.brres"],
        )
        self.assertEqual(objects["archive_refs"], ["HomeMenu/homeBtn.arc", "MapObj.carc"])


class DtkAsmTests(unittest.TestCase):
    def test_parse_dtk_asm(self) -> None:
        sample = (
            "# 0x800084FC..0x80008680 | size: 0x184\n"
            ".text\n"
            "# .text:0x0 | 0x800084FC | size: 0x4\n"
            ".fn pad_03_800084FC_text, local\n"
            ".endfn pad_03_800084FC_text\n"
            "# .text:0x4 | 0x80008500 | size: 0x4\n"
            ".fn fn_80008500, global\n"
            ".endfn fn_80008500\n"
            "# .text:0x8 | 0x80008504 | size: 0xC\n"
            ".fn gap_03_80008504_text, global\n"
            ".endfn gap_03_80008504_text\n"
            "# .text:0x14 | 0x80008510 | size: 0x8\n"
            ".fn fn_80008510, global\n"
            ".endfn fn_80008510\n"
            "# .init:0x0 | 0x80004000 | size: 0x1C\n"
            ".fn __start, global\n"
            ".endfn __start\n"
        )
        with tempfile.TemporaryDirectory() as directory:
            asm_dir = Path(directory)
            (asm_dir / "a.s").write_text(sample, encoding="utf-8")
            parsed = analyze_exec.parse_dtk_asm(asm_dir)
        self.assertEqual(
            parsed["functions"],
            [(0x80008500, 4, "text"), (0x80008510, 8, "text")],
        )
        self.assertEqual(parsed["counts"], {"gap": 1, "pad": 1, "other": 1})
        self.assertEqual(parsed["asm_files"], 1)


class CliTests(unittest.TestCase):
    def test_cli_without_functions(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            dol = root / "Fake.dol"
            dol.write_bytes(make_dol(data=b"RPBowScene/\x00G3D/sun.brres\x00MapObj.carc\x00"))
            out = root / "out"
            code = analyze_exec.main([str(dol), "--no-functions", "--out", str(out)])
            self.assertEqual(code, 0)
            summary = json.loads((out / "summary.json").read_text(encoding="utf-8"))
            self.assertEqual(summary["entry_point"], 0x80006310)
            self.assertIn("skipped", summary["function_map"])
            self.assertEqual(summary["scenes"]["scene_names"], ["RPBowScene"])
            self.assertEqual(summary["scenes"]["model_ref_count"], 1)
            self.assertEqual(summary["scenes"]["archive_ref_count"], 1)
            self.assertIn("RPBowScene", (out / "scenes.txt").read_text(encoding="utf-8"))

    def test_cli_missing_file(self) -> None:
        self.assertEqual(analyze_exec.main(["does-not-exist.dol", "--no-functions"]), 1)


if __name__ == "__main__":
    unittest.main()
