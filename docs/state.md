# State

This file is authoritative for where the project stands. Read it before any work. Last updated by the foundation commit.

## Done

- Foundation repo: `README.md`, `AGENTS.md`, `CLAUDE.md`, `LICENSE` (GPL-3.0), `THIRD-PARTY.md`, `.gitignore`, docs system, `reports/` area and `.github/workflows/ci.yml`.
- Original C++20 `core/` library and tests: canonical Wii input frame with fixed wire format and checksum; Wiimote core report parser (buttons, accelerator high bytes, LED/rumble and data-report builders, pairing PIN); Quest Touch mapping for single-Wiimote and Wiimote+Nunchuk modes with left-handed swap; snap-turn comfort state; six-character room code codec.
- Python tools and tests: `tools/validate_disc.py` (raw ISO header check and SHA-256) and `tools/check_repo.py` (required files, doc sections, no tracked artefacts).

## Verification status

The core tests, tool tests and repo check were written in a chat without a shell. They have **not been run** yet. The CI workflow exists but its first run has not been observed. Record the first real run in `reports/`.

## In progress

- None.

## Open questions

1. Can a Quest 3S app open raw Classic Bluetooth HID/L2CAP access to Wii Remotes, including Nunchuk and MotionPlus data, on Horizon OS? Untested; spike is `P0.8`. Seen in plan and `core/` parser scope.
2. PC paths are placeholders in `AGENTS.md` and `docs/handoff-prompt.md`: `<PC_REPO_PATH>`, `<SP2E01_IMAGE>`, `<VWII_FACELIB_DIR>`, `<KEYSTORE_PATH>`. Owner must fill them in.
3. What are the exact SHA-256 hashes and internal layout of the owner's `SP2E01` disc and its two game executables? Unknown; `tools/validate_disc.py` reads only the header. Seen in `docs/data-and-licences.md`.
4. Which Wiicompiled and aurora commits will be pinned, and are all dependency licences confirmed? Unknown; table in `THIRD-PARTY.md` has no pins yet.
5. Is the owner's dump a raw ISO, or does it need conversion from RVZ/WBFS before the current validator can read it? Unknown.

## Next step

`P0.4` in [roadmap.md](roadmap.md): on the Windows PC, run the safety net, validate `<SP2E01_IMAGE>` with `tools/validate_disc.py`, and commit a short report under `reports/`.
