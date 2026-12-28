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


class ValidateDiscTests(unittest.TestCase):
    def test_accepts_sp2e01_header(self) -> None:
        info = validate_disc.validate_header(synthetic_header())
        self.assertEqual(info["game_id"], "SP2E01")
        self.assertEqual(info["disc_number"], 0)
        self.assertEqual(info["version"], 0)
        self.assertTrue(info["magic_ok"])
        self.assertEqual(info["expected_game_id"], "SP2E01")

    def test_inspect_image_accepts_and_hashes(self) -> None:
        body = synthetic_header() + b"\x00" * 64
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "combo.iso"
            path.write_bytes(body)
            info = validate_disc.inspect_image(path)
            self.assertTrue(info["accepted"])
            self.assertEqual(info["size_bytes"], len(body))
            self.assertEqual(info["sha256"], hashlib.sha256(body).hexdigest())

            no_hash = validate_disc.inspect_image(path, hash_file=False)
            self.assertIsNone(no_hash["sha256"])

    def test_rejects_other_game_id(self) -> None:
        body = synthetic_header(game_id=b"RZTE01") + b"\x00" * 16
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "other.iso"
            path.write_bytes(body)
            info = validate_disc.inspect_image(path, hash_file=False)
            self.assertFalse(info["accepted"])
            self.assertEqual(info["game_id"], "RZTE01")

    def test_rejects_bad_magic(self) -> None:
        header = bytearray(synthetic_header())
        header[0x18:0x1C] = b"\x00\x00\x00\x00"
        info = validate_disc.validate_header(bytes(header))
        self.assertFalse(info["magic_ok"])

    def test_short_header_raises(self) -> None:
        with self.assertRaises(ValueError):
            validate_disc.validate_header(b"SP2E01" + b"\x00" * 10)

    def test_cli_exit_codes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            good = Path(directory) / "good.iso"
            good.write_bytes(synthetic_header() + b"\x00" * 16)
            bad = Path(directory) / "bad.iso"
            bad.write_bytes(synthetic_header(game_id=b"RZTE01") + b"\x00" * 16)
            self.assertEqual(validate_disc.main([str(good), "--skip-hash"]), 0)
            self.assertEqual(validate_disc.main([str(bad), "--skip-hash"]), 2)


if __name__ == "__main__":
    unittest.main()
