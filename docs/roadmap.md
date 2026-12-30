# Roadmap

Tasks in order. Status values: `pending`, `in progress`, `done`, `blocked`. Do not start a later task while an earlier one is open unless the owner says so. Each finished task updates this file and `docs/state.md`.

## P0 - Foundation

| ID | Task | Status | Notes |
| --- | --- | --- | --- |
| P0.1 | Clean-room repo, licence, gitignore, multi-agent docs system, reports area | done | Foundation commit |
| P0.2 | Original `core/` input, comfort and room-code modules with unit tests | done | CI run #1 passed; see `docs/state.md` |
| P0.3 | Repo tools (`validate_disc.py`, `check_repo.py`), tool tests and CI workflow | done | CI run #1 passed |
| P0.4 | PC baseline and `SP2E01` intake: run the safety net, validate the owner's extracted disc folder, record layout, header and system-file hashes in a report | done | Safety net passed on the owner's Windows PC (CMake 4.5.2 + MinGW-w64 GCC 16.2.0 via Scoop); `validate_disc.py` accepted the folder (`DATA/sys/boot.bin`, header `SP2E01`, all layout items present). Report: `reports/20261229-p0.4-sp2e01-intake.md` |
| P0.5 | Pin general infrastructure: Wiicompiled translator/runtime, aurora/Dawn and other libraries; record commits and confirmed licences | done | Pins and confirmed licences in `THIRD-PARTY.md`; nothing vendored or built. Report: `reports/20261229-p0.5-infrastructure-pins.md` |
| P0.6 | Windows setup builder skeleton in C#/.NET 8 (Avalonia shell, pinned tool downloads, keystore handling) | done | `setup/` solution built and 26 core tests passed on the owner's PC (.NET SDK 8.0.428 installed); real `dtk` 1.9.1 download verified; window not opened; no APK build yet. Report: `reports/20261229-p0.6-setup-builder-skeleton.md` |
| P0.7 | OpenXR "hello VR" target: Windows PC build runnable in Meta XR Simulator, plus Quest app shell and Android build | done | Windows target ran 120 frames under Meta XR Simulator 210.0 (D3D11, 1680x1760 per eye, Touch grip poses valid). Quest NativeActivity shell APK built and debug-signed with Android SDK/NDK 36/30; not installed or run on a Quest. CI run #12 passed all jobs (including the new `vr` job). Report: `reports/20261230-p0.7-openxr-hello-vr.md` |
| P0.8 | Real Wii Remote Classic Bluetooth HID spike on Quest 3S | blocked | Blocked on Quest access (owner away until 4 January, year not stated). Owner said on 2026-12-30 to continue with PC-only work while it waits. Needs Quest for the Android Bluetooth layer; the simulator only supplies simulated Touch controllers. If raw HID is blocked, document contingency before input work depends on it |

## P1 - First playable vertical slice

| ID | Task | Status | Notes |
| --- | --- | --- | --- |
| P1.1 | Own `SP2E01` analysis: inspect both game executables in the extracted folder, record hashes, entry points, own function maps and scene/object logging | done | Done on the PC while P0.8 waited for the Quest (owner said to continue with PC-only work). Both DOLs hashed; entry `0x80006310`; own address-based function map via pinned dtk (14,528 / 33,813 named functions); static scene/object reference lists; no `RFLRes01.arc`/`RFL_Res.dat` in the extracted folder (both DOLs use `/shared2/menu/FaceLib/` paths). Runtime scene/object load logging waits for P1.2. No maps or hooks from other sports ports. CI run #14 passed. Report: `reports/20261230-p1.1-sp2e01-executables.md` |
| P1.2 | Both game profiles boot on Quest through the generic runtime and aurora; saves and vWii Miis wired | in progress | PC-side build done: both DOLs translated (2,388 / 2,583 functions) and linked as `WiiCompiled.exe` (sports + resort). Both boot the runtime and load data, then stop because the pinned runtime hard-codes Mario Kart Wii addresses (ctor tables, entry 0x800060A4, MEM2 arena) that read as bogus pointers on Wii Sports memory (0x8023E53C). Runtime is MKWii-specific and needs per-game address tables before either profile boots. Mii resources: no `RFLRes01.arc`/`RFL_Res.dat` on disc; both DOLs use `/shared2/menu/FaceLib/` (system). On-device boot, saves and vWii Miis still wait for Quest/Wii U. Report: `reports/20261230-p1.2-pc-side-runtime-build.md` |
| P1.3 | Quest Touch input modes and first-person Bowling in both games | pending | Quest controllers only in this task; real Wiimote is P2.1. Simulated Touch controllers in Meta XR Simulator allow functional PC checks before the Quest is available |
| P1.4 | Native-resolution 72 Hz pipeline: stereo, dynamic scale, upscaling, foveation and visual frame pacing | pending | 1832x1920 per eye target. Simulator checks stereo output and UI; only the Quest 3S validates 72 Hz, foveation and frame pacing |
| P1.5 | Offline Wuhu Island slice: asset cooker, Wuhu Town/beach/road loop, walk/run/bike/drive, Bowling venue handoff | pending | Slice, not full island. Logic can be exercised in the PC simulator before Quest access |
| P1.6 | Vertical slice verification: 10-minute frame run, 30-minute soak, offline relaunch, frame trace report | pending | Owner runs on Quest 3S; after 4 January |

## P2 - Complete single-player

| ID | Task | Status | Notes |
| --- | --- | --- | --- |
| P2.1 | Real Wii Remote, Nunchuk and MotionPlus support end to end | pending | Up to four remotes; depends on P0.8; hardware validation after 4 January |
| P2.2 | Remaining Wii Sports and all Resort sports/modes with our camera presets | pending | First-person for chosen modes, diorama fallback for the rest |
| P2.3 | Full Wuhu Island free roam, all sport venues and vehicles | pending | Expands P1.5 |
| P2.4 | Performance pass across every scene; optional 90 Hz only where stable | pending | 72 Hz remains guaranteed |

## P3 - Online

| ID | Task | Status | Notes |
| --- | --- | --- | --- |
| P3.1 | Online protocol, room-code sports lockstep and shared free-roam room | pending | Rooms first; host-authoritative free roam |
| P3.2 | Dedicated regional room servers and public rooms, with moderation controls | pending | Depends on player numbers and owner decision |

## P4 - Later

| ID | Task | Status | Notes |
| --- | --- | --- | --- |
| P4.1 | vWii/Wii cross-play client using the reserved input-frame protocol | pending | Outside the first online release |

The app's task panel is not visible to the PC agents, so a finished task is recorded here and the owner ticks it in the app.
