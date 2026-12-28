from __future__ import annotations

import unittest

from tools import check_repo


class CheckRepoTests(unittest.TestCase):
    def test_current_repository_passes(self) -> None:
        self.assertEqual(check_repo.check_repository(check_repo.REPO_ROOT), [])

    def test_empty_directory_reports_missing_files(self) -> None:
        import tempfile
        from pathlib import Path

        with tempfile.TemporaryDirectory() as directory:
            errors = check_repo.check_repository(Path(directory))
        self.assertIn("missing required file: AGENTS.md", errors)
        self.assertIn("missing required file: docs/state.md", errors)

    def test_artefact_names(self) -> None:
        for name in ("game.iso", "Wii Sports.rvz", "signing.keystore", "RFL_DB.dat", "run.log"):
            self.assertTrue(check_repo.is_artefact_name(name), name)
        for name in ("README.md", "wiimote_state.cpp", "test_harness.h", "state.md"):
            self.assertFalse(check_repo.is_artefact_name(name), name)


if __name__ == "__main__":
    unittest.main()
