# State

This file is authoritative for where the project stands. Read it before any work. Last updated after the Windows CI baseline passed.

## Done

- Foundation repo: `README.md`, `AGENTS.md`, `CLAUDE.md`, `LICENSE` (GPL-3.0), `THIRD-PARTY.md`, `.gitignore`, docs system, `reports/` area and `.github/workflows/ci.yml`.
- Original C++20 `core/` library and tests: canonical Wii input frame with fixed wire format and checksum; Wiimote core report parser (buttons, accelerator high bytes, LED/rumble and data-report builders, pairing PIN); Quest Touch mapping for single-Wiimote and Wiimote+Nunchuk modes with left-handed swap; snap-turn comfort state; six-character room code codec.
- Python tools and tests: `tools/validate_disc.py` (raw ISO header check and SHA-256) and `tools/check_repo.py` (required files, doc sections, no tracked artefacts).

## Verification status

GitHub Actions workflow `ci` runs on `ubuntu-latest` and `windows-latest`. Run #4 on commit `caf1f7a` completed with status Success (46s): Linux core build/CTest and tool checks, plus a `windows` job that passed the core build/CTest (MSVC), Python tool tests and repo check. Per-step logs were not opened; the result is from the run summary. Details: [reports/20261228-p0.4-windows-safety-net.md](../reports/20261228-p0.4-windows-safety-net.md). Still unverified: the owner's own PC, and any real `SP2E01` image.

## In progress

- `P0.4`: Windows CI baseline passed. Still open: running `tools/validate_disc.py` against `<SP2E01_IMAGE>` and recording its header and SHA-256. This chat has no shell or access to the disc image; that part needs a PC agent.

## Availability

The owner has no access to the Wii U or Meta Quest until 4 January (year not stated; seen in the owner's messages in this chat). A Windows native OpenXR build can run under Meta XR Simulator on the PC, so functional VR work does not have to wait for the headset: `P0.7` now includes a Windows simulator target, and simulated Touch input and visual checks can be exercised in `P1.3` and `P1.4`. The simulator does not reproduce Quest performance, thermals, foveation, Android Bluetooth or the Quest OS. Real Quest install and Touch checks (`P0.7`), the real-Wiimote HID spike (`P0.8`), the on-device run (`P1.6`) and hardware validation (`P2.1`) still wait for the Quest. The owner's own vWii Miis (`P1.2`) wait for the Wii U; booting with default or temporary Miis should be tried first. `P0.4`, `P0.5` and `P0.6` need only the PC and disc image.

## Open questions

1. Can a Quest 3S app open raw Classic Bluetooth HID/L2CAP access to Wii Remotes, including Nunchuk and MotionPlus data, on Horizon OS? Untested; spike is `P0.8`. Seen in plan and `core/` parser scope.
2. PC paths are placeholders in `AGENTS.md` and `docs/handoff-prompt.md`: `<PC_REPO_PATH>`, `<SP2E01_IMAGE>`, `<VWII_FACELIB_DIR>`, `<KEYSTORE_PATH>`. Owner must fill them in.
3. What are the exact SHA-256 hashes and internal layout of the owner's `SP2E01` disc and its two game executables? Unknown; `tools/validate_disc.py` reads only the header. Seen in `docs/data-and-licences.md`.
4. Which Wiicompiled and aurora commits will be pinned, and are all dependency licences confirmed? Unknown; table in `THIRD-PARTY.md` has no pins yet.
5. Is the owner's dump a raw ISO, or does it need conversion from RVZ/WBFS before the current validator can read it? Unknown.
6. Does `SP2E01` contain Mii face resources (`RFLRes01.arc` / `RFL_Res.dat`), so face parts come from the disc instead of firmware or vWii NAND? Unknown; verify on the extracted disc in `P1.1`. See `docs/data-and-licences.md`.
7. Will any system file still be missing once the disc and free replacement IPL fonts are available, or is NUSDownloader needed as a fallback? Unknown; hold off on downloading firmware until `P1.1` / `P1.2` show a gap.

## Next step

`P0.4` in [roadmap.md](roadmap.md): run `tools/validate_disc.py` on the Windows PC against `<SP2E01_IMAGE>` and commit the `SP2E01` header/SHA-256 report under `reports/`. The Windows CI baseline is in place; no Quest or Wii U is needed.
