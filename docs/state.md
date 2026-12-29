# State

This file is authoritative for where the project stands. Read it before any work. Last updated after P0.6 completed on the owner's Windows PC.

## Done

- Foundation repo: `README.md`, `AGENTS.md`, `CLAUDE.md`, `LICENSE` (GPL-3.0), `THIRD-PARTY.md`, `.gitignore`, docs system, `reports/` area and `.github/workflows/ci.yml`.
- Original C++20 `core/` library and tests: canonical Wii input frame with fixed wire format and checksum; Wiimote core report parser (buttons, accelerator high bytes, LED/rumble and data-report builders, pairing PIN); Quest Touch mapping for single-Wiimote and Wiimote+Nunchuk modes with left-handed swap; snap-turn comfort state; six-character room code codec.
- Python tools and tests: `tools/validate_disc.py` (validates an extracted `SP2E01` disc folder via `sys/boot.bin`, reports layout and hashes system files) and `tools/check_repo.py` (required files, doc sections, no tracked artefacts).
- `P0.4`: safety net passed on the owner's Windows PC (Python 3.15.2; CMake 4.5.2 and MinGW-w64 GCC 16.2.0 installed via Scoop; no MSVC, so CMake used `-G "MinGW Makefiles"`). `tools/validate_disc.py` accepted the owner's extracted `SP2E01` folder: header `SP2E01`, disc number 0, version 0, magic ok; `sys/` (all five files) and `files/` present; system-file SHA-256 recorded in [reports/20261229-p0.4-sp2e01-intake.md](../reports/20261229-p0.4-sp2e01-intake.md).
- `P0.5`: general infrastructure pinned in `THIRD-PARTY.md` from the GitHub REST API on 2026-12-29: Wiicompiled translator/generic runtime (`patchzyy/Wiicompiled`, GPL-3.0, `0978434`), its aurora submodule (`patchzyy/aurora-wiicompiled`, MIT, `d07b6c4`; upstream `encounter/aurora`, MIT, `f77492f`), Dawn (BSD-3-Clause), SDL3 (zlib), OpenXR-SDK (Apache-2.0, 1.1.67), Jolt Physics (MIT), meshoptimizer (MIT), libdatachannel and libjuice (MPL-2.0), and tools Dolphin (GPL-2.0-or-later), dtk (Apache-2.0/MIT), NUSDownloader (GPL-3.0). Nothing vendored, cloned or built. Report: [reports/20261229-p0.5-infrastructure-pins.md](../reports/20261229-p0.5-infrastructure-pins.md).
- `P0.6`: setup builder skeleton under `setup/` (C#/.NET 8 solution): `Setup.Core` (pin manifest validation, SHA-256/size download cache in `.tools/setup/`, keystore path rules and `local/android/keystore.properties` writer), `Setup.App` (Avalonia 11.3.24 window shell, plus headless `--verify-tools`), `Setup.Core.Tests` (26 xUnit tests) and `setup/pins/tools.json` with one pin (`dtk` 1.9.1, Windows x64, SHA-256 verified by a real download). `.NET 8 SDK 8.0.428` was installed on the owner's PC with `dotnet-install.ps1`. CI has a new `setup` job. No APK build or signing yet; the window was not opened. Report: [reports/20261229-p0.6-setup-builder-skeleton.md](../reports/20261229-p0.6-setup-builder-skeleton.md).

## Verification status

GitHub Actions workflow `ci` runs on `ubuntu-latest` and `windows-latest`, plus a `setup` job on `windows-latest` with .NET 8. Run #4 on commit `caf1f7a` completed with status Success (46s): Linux core build/CTest and tool checks, plus a `windows` job that passed the core build/CTest (MSVC), Python tool tests and repo check. Per-step logs were not opened; the result is from the run summary. Details: [reports/20261228-p0.4-windows-safety-net.md](../reports/20261228-p0.4-windows-safety-net.md). Run #6 on commit `480082f` also passed (42s) with the updated extracted-folder validator tests; details in [reports/20261229-p0.4-folder-validator.md](../reports/20261229-p0.4-folder-validator.md). Run #8 on commit `311d53d` passed after the P0.4 push. Run #9 on commit `2699242` passed after the P0.5 push, before the `setup` CI job existed. Local Windows PC runs on 2026-12-29: on base `53ab0be` the full safety net passed and `validate_disc.py` accepted the real extracted `SP2E01` folder ([reports/20261229-p0.4-sp2e01-intake.md](../reports/20261229-p0.4-sp2e01-intake.md)); on base `311d53d` the safety net passed before and after the `P0.5` doc edits ([reports/20261229-p0.5-infrastructure-pins.md](../reports/20261229-p0.5-infrastructure-pins.md)); on base `2699242` the safety net passed and the setup builder built, passed 26/26 tests and verified the real `dtk` download ([reports/20261229-p0.6-setup-builder-skeleton.md](../reports/20261229-p0.6-setup-builder-skeleton.md)). Run #10 on commit `9c51e0c` (P0.6) passed: `core`, `tools`, `windows` and the new `setup` job all completed with success.

## In progress

- Nothing in progress. Next pending task: `P0.7`.

## Availability

The owner has no access to the Wii U or Meta Quest until 4 January (year not stated; seen in the owner's messages in this chat). A Windows native OpenXR build can run under Meta XR Simulator on the PC, so functional VR work does not have to wait for the headset: `P0.7` now includes a Windows simulator target, and simulated Touch input and visual checks can be exercised in `P1.3` and `P1.4`. The simulator does not reproduce Quest performance, thermals, foveation, Android Bluetooth or the Quest OS. Real Quest install and Touch checks (`P0.7`), the real-Wiimote HID spike (`P0.8`), the on-device run (`P1.6`) and hardware validation (`P2.1`) still wait for the Quest. The owner's own vWii Miis (`P1.2`) wait for the Wii U; booting with default or temporary Miis should be tried first. `P0.5` and `P0.6` need only the PC.

## Open questions

1. Can a Quest 3S app open raw Classic Bluetooth HID/L2CAP access to Wii Remotes, including Nunchuk and MotionPlus data, on Horizon OS? Untested; spike is `P0.8`. Seen in plan and `core/` parser scope.
2. PC paths in `AGENTS.md` and `docs/handoff-prompt.md`: the repo clone and `<SP2E01_FOLDER>` (`C:\users\dante\ExtractedROM`) are filled in. `<VWII_FACELIB_DIR>` and `<KEYSTORE_PATH>` are still placeholders; the owner must fill them in.
3. SHA-256 hashes of the owner's system files are known (`reports/20261229-p0.4-sp2e01-intake.md`). The internal layout and entry points of the two game executables are `Unknown`; to check in `P1.1`.
4. Pins are recorded (`THIRD-PARTY.md`, `P0.5`). Unknowns left: whether the pinned aurora fork builds against the pinned Dawn commit with our toolchain, whether the Wiicompiled runtime needs patches for our Quest/OpenXR and Android layer, which SDL3 and OpenXR release tags to use, and which transitive Wiicompiled dependencies are needed on Android. Check in `P0.7` when the first runtime build happens.
5. The owner's WBFS extraction layout is known: a wrapper folder with `DATA/` holding `sys/`, `files/`, `disc/`, `cert.bin`, `h3.bin`, `ticket.bin`, `tmd.bin`, with `sys/boot.bin` at `DATA/sys/boot.bin`. The validator accepted it as one nested folder.
6. Does `SP2E01` contain Mii face resources (`RFLRes01.arc` / `RFL_Res.dat`), so face parts come from the disc instead of firmware or vWii NAND? Unknown; verify on the extracted disc in `P1.1`. See `docs/data-and-licences.md`.
7. Will any system file still be missing once the disc and free replacement IPL fonts are available, or is NUSDownloader needed as a fallback? Unknown; hold off on downloading firmware until `P1.1` / `P1.2` show a gap.
8. Setup builder: the Avalonia window was never opened or viewed; which extra tools (LLVM, Android SDK/NDK, .NET for the translator) the builder must download and their pins; whether the real APK build and signing work. Check in `P0.7` and later tasks.

## Next step

`P0.7` in [roadmap.md](roadmap.md): OpenXR "hello VR" target: Windows PC build runnable in Meta XR Simulator, plus Quest app shell and Android build. The handoff prompt in [handoff-prompt.md](handoff-prompt.md) has the first-task steps.
