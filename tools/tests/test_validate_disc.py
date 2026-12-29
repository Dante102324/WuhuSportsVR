from __future__ import annotations

import hashlib
import tempfile
import unittest
from pathlib import Path

from tools import validate_disc

WII_MAGIC = bytes.fromhex("5d1c9ea3")


def synthetic_header(game_id: bytes = b"SP2E01", disc: int = 0, version: int = 0) -> bytes:
    header = bytearray(0x20)
    header[0:6] = game_id
    header[6] = disc
    header[7] = version
    header[0x18:0x1C] = WII_MAGIC
    return bytes(header)


def make_extracted_disc(
    root: Path,
    game_id: bytes = b"SP2E01",
    magic_ok: bool = True,
    with_main_dol: bool = True,
    nested: str | None = None,
) -> Path:
    """Create a synthetic Dolphin/wit-style extracted disc folder."""
    target = root / nested if nested else root
    (target / "sys").mkdir(parents=True, exist_ok=True)
    (target / "files").mkdir(exist_ok=True)
    header = bytearray(synthetic_header(game_id=game_id))
    if not magic_ok:
        header[0x18:0x1C] = b"\x00\x00\x00\x00"
    (target / "sys" / "boot.bin").write_bytes(bytes(header) + b"\x00" * 64)
    if with_main_dol:
        (target / "sys" / "main.dol").write_bytes(b"fake-main-dol")
    (target / "sys" / "fst.bin").write_bytes(b"fake-fst")
    (target / "sys" / "bi2.bin").write_bytes(b"fake-bi2")
    (target / "sys" / "apploader.img").write_bytes(b"fake-apploader")
    return target


class ValidateDiscTests(unittest.TestCase):
    def test_accepts_sp2e01_header(self) -> None:
        info = validate_disc.validate_header(synthetic_header())
        self.assertEqual(info["game_id"], "SP2E01")
        self.assertEqual(info["disc_number"], 0)
        self.assertEqual(info["version"], 0)
        self.assertTrue(info["magic_ok"])
        self.assertEqual(info["expected_game_id"], "SP2E01")

    def test_inspect_folder_accepts_and_hashes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = make_extracted_disc(Path(directory) / "SP2E01")
            info = validate_disc.inspect_folder(root)
            self.assertTrue(info["accepted"])
            self.assertEqual(info["header_source"], "sys/boot.bin")
            self.assertTrue(all(info["layout"].values()))
            boot_bytes = (root / "sys" / "boot.bin").read_bytes()
            main_bytes = (root / "sys" / "main.dol").read_bytes()
            self.assertEqual(
                info["hashes"]["sys/boot.bin"], hashlib.sha256(boot_bytes).hexdigest()
            )
            self.assertEqual(
                info["hashes"]["sys/main.dol"], hashlib.sha256(main_bytes).hexdigest()
            )

            no_hash = validate_disc.inspect_folder(root, hash_file=False)
            self.assertIsNone(no_hash["hashes"])

    def test_accepts_one_nested_extracted_folder(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            outer = Path(directory) / "dump"
            inner = make_extracted_disc(outer, nested="SP2E01")
            info = validate_disc.inspect_folder(outer)
            self.assertTrue(info["accepted"])
            self.assertEqual(Path(info["root"]), inner)

    def test_missing_main_dol_is_reported_but_header_can_pass(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = make_extracted_disc(Path(directory) / "SP2E01", with_main_dol=False)
            info = validate_disc.inspect_folder(root, hash_file=False)
            self.assertTrue(info["accepted"])
            self.assertFalse(info["layout"]["sys/main.dol"])
            self.assertEqual(info["hashes"], None)

    def test_rejects_other_game_id(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = make_extracted_disc(Path(directory) / "other", game_id=b"RZTE01")
            info = validate_disc.inspect_folder(root, hash_file=False)
            self.assertFalse(info["accepted"])
            self.assertEqual(info["game_id"], "RZTE01")

    def test_rejects_bad_magic(self) -> None:
        header = bytearray(synthetic_header())
        header[0x18:0x1C] = b"\x00\x00\x00\x00"
        info = validate_disc.validate_header(bytes(header))
        self.assertFalse(info["magic_ok"])

    def test_bad_magic_in_folder_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = make_extracted_disc(Path(directory) / "bad", magic_ok=False)
            info = validate_disc.inspect_folder(root, hash_file=False)
            self.assertFalse(info["accepted"])
            self.assertFalse(info["magic_ok"])

    def test_rejects_file_input(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "combo.wbfs"
            path.write_bytes(b"not a folder")
            with self.assertRaises(ValueError):
                validate_disc.inspect_folder(path)

    def test_missing_boot_bin_raises(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(ValueError):
                validate_disc.inspect_folder(Path(directory))

    def test_short_header_raises(self) -> None:
        with self.assertRaises(ValueError):
            validate_disc.validate_header(b"SP2E01" + b"\x00" * 10)

    def test_cli_exit_codes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            good = make_extracted_disc(Path(directory) / "good")
            bad = make_extracted_disc(Path(directory) / "bad", game_id=b"RZTE01")
            not_a_folder = Path(directory) / "image.iso"
            not_a_folder.write_bytes(b"not a folder")
            self.assertEqual(validate_disc.main([str(good), "--skip-hash"]), 0)
            self.assertEqual(validate_disc.main([str(bad), "--skip-hash"]), 2)
            self.assertEqual(validate_disc.main([str(not_a_folder), "--skip-hash"]), 1)


if __name__ == "__main__":
    unittest.main()
