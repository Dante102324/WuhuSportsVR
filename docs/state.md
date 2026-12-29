# State

This file is authoritative for where the project stands. Read it before any work. Last updated after P0.4 completed on the owner's Windows PC.

## Done

- Foundation repo: `README.md`, `AGENTS.md`, `CLAUDE.md`, `LICENSE` (GPL-3.0), `THIRD-PARTY.md`, `.gitignore`, docs system, `reports/` area and `.github/workflows/ci.yml`.
- Original C++20 `core/` library and tests: canonical Wii input frame with fixed wire format and checksum; Wiimote core report parser (buttons, accelerator high bytes, LED/rumble and data-report builders, pairing PIN); Quest Touch mapping for single-Wiimote and Wiimote+Nunchuk modes with left-handed swap; snap-turn comfort state; six-character room code codec.
- Python tools and tests: `tools/validate_disc.py` (validates an extracted `SP2E01` disc folder via `sys/boot.bin`, reports layout and hashes system files) and `tools/check_repo.py` (required files, doc sections, no tracked artefacts).
- `P0.4`: safety net passed on the owner's Windows PC (Python 3.15.2; CMake 4.5.2 and MinGW-w64 GCC 16.2.0 installed via Scoop; no MSVC, so CMake used `-G "MinGW Makefiles"`). `tools/validate_disc.py` accepted the owner's extracted `SP2E01` folder: header `SP2E01`, disc number 0, version 0, magic ok; `sys/` (all five files) and `files/` present; system-file SHA-256 recorded in [reports/20261229-p0.4-sp2e01-intake.md](../reports/20261229-p0.4-sp2e01-intake.md).

## Verification status

GitHub Actions workflow `ci` runs on `ubuntu-latest` and `windows-latest`. Run #4 on commit `caf1f7a` completed with status Success (46s): Linux core build/CTest and tool checks, plus a `windows` job that passed the core build/CTest (MSVC), Python tool tests and repo check. Per-step logs were not opened; the result is from the run summary. Details: [reports/20261228-p0.4-windows-safety-net.md](../reports/20261228-p0.4-windows-safety-net.md). Run #6 on commit `480082f` also passed (42s) with the updated extracted-folder validator tests; details in [reports/20261229-p0.4-folder-validator.md](../reports/20261229-p0.4-folder-validator.md). Local Windows PC run on base commit `53ab0be` (2026-12-29): tool tests 14/14 OK, `check_repo.py` passed, core built with MinGW-w64 GCC 16.2.0, CTest 1/1 passed, and `validate_disc.py` exit 0 on the owner's real extracted `SP2E01` folder; details in [reports/20261229-p0.4-sp2e01-intake.md](../reports/20261229-p0.4-sp2e01-intake.md). That run was not pushed, so CI has not run on the report commit yet.

## In progress

- Nothing in progress. Next pending task: `P0.5`.

## Availability

The owner has no access to the Wii U or Meta Quest until 4 January (year not stated; seen in the owner's messages in this chat). A Windows native OpenXR build can run under Meta XR Simulator on the PC, so functional VR work does not have to wait for the headset: `P0.7` now includes a Windows simulator target, and simulated Touch input and visual checks can be exercised in `P1.3` and `P1.4`. The simulator does not reproduce Quest performance, thermals, foveation, Android Bluetooth or the Quest OS. Real Quest install and Touch checks (`P0.7`), the real-Wiimote HID spike (`P0.8`), the on-device run (`P1.6`) and hardware validation (`P2.1`) still wait for the Quest. The owner's own vWii Miis (`P1.2`) wait for the Wii U; booting with default or temporary Miis should be tried first. `P0.5` and `P0.6` need only the PC.

## Open questions

1. Can a Quest 3S app open raw Classic Bluetooth HID/L2CAP access to Wii Remotes, including Nunchuk and MotionPlus data, on Horizon OS? Untested; spike is `P0.8`. Seen in plan and `core/` parser scope.
2. PC paths in `AGENTS.md` and `docs/handoff-prompt.md`: the repo clone and `<SP2E01_FOLDER>` (`C:\users\dante\ExtractedROM`) are filled in. `<VWII_FACELIB_DIR>` and `<KEYSTORE_PATH>` are still placeholders; the owner must fill them in.
3. SHA-256 hashes of the owner's system files are known (`reports/20261229-p0.4-sp2e01-intake.md`). The internal layout and entry points of the two game executables are `Unknown`; to check in `P1.1`.
4. Which Wiicompiled and aurora commits will be pinned, and are all dependency licences confirmed? Unknown; table in `THIRD-PARTY.md` has no pins yet. This is task `P0.5`.
5. The owner's WBFS extraction layout is known: a wrapper folder with `DATA/` holding `sys/`, `files/`, `disc/`, `cert.bin`, `h3.bin`, `ticket.bin`, `tmd.bin`, with `sys/boot.bin` at `DATA/sys/boot.bin`. The validator accepted it as one nested folder.
6. Does `SP2E01` contain Mii face resources (`RFLRes01.arc` / `RFL_Res.dat`), so face parts come from the disc instead of firmware or vWii NAND? Unknown; verify on the extracted disc in `P1.1`. See `docs/data-and-licences.md`.
7. Will any system file still be missing once the disc and free replacement IPL fonts are available, or is NUSDownloader needed as a fallback? Unknown; hold off on downloading firmware until `P1.1` / `P1.2` show a gap.

## Next step

`P0.5` in [roadmap.md](roadmap.md): pin general Wii infrastructure (Wiicompiled translator/runtime, aurora/Dawn and the other planned libraries) in `THIRD-PARTY.md`: record exact commits and confirmed licences, no game-specific recomp sources, no Quest or Wii U needed. The handoff prompt in [handoff-prompt.md](handoff-prompt.md) has the first-task steps.
