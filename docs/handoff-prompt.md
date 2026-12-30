# Handoff prompt

Paste the block below into a new agent session (Freebuff, Antigravity, or a new thread in FreeMilk). Fill the four placeholders from `AGENTS.md` first.

```text
You are picking up Wuhu Sports VR, a clean-room standalone Meta Quest 3S recomp of Wii Sports and Wii Sports Resort from the owner's own US combo disc (SP2E01).

Repo on this Windows PC: C:\Users\dante\.config\freebuff-desktop\local-projects\359f6e86-9478-476c-a0c0-a41792a96ee7\.repo (Freebuff workspace clone; the owner can move it)
Extracted disc folder (SP2E01 WBFS dump unpacked; sys/boot.bin is at DATA/sys/boot.bin): C:\users\dante\ExtractedROM
vWii FaceLib/Mii export: <VWII_FACELIB_DIR>
APK signing keystore (not needed for the first task): <KEYSTORE_PATH>

Read the repo first, in this order:
1. AGENTS.md
2. CLAUDE.md
3. docs/state.md
4. docs/README.md
Then read docs/roadmap.md, docs/clean-room.md, docs/architecture.md and docs/code-map.md before editing.

Setup and safety net (run from the repo root; README has the same commands):
  python -m unittest discover -s tools/tests -t . -v
  python tools/check_repo.py
  cmake -S core -B build/core -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
  cmake --build build/core
  ctest --test-dir build/core --output-on-failure
  dotnet build setup/WuhuSportsVR.Setup.sln -c Release
  dotnet test setup/tests/Setup.Core.Tests/Setup.Core.Tests.csproj -c Release --no-build
  cmake -S app -B build/app -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
  cmake --build build/app

Where things stand: docs/state.md is authoritative. P0.4 is done: the safety net passed on this PC (CMake 4.5.2 and MinGW-w64 GCC 16.2.0 installed via Scoop; no MSVC, so pass `-G "MinGW Makefiles"` to CMake), and `tools/validate_disc.py` accepted the owner's extracted `SP2E01` folder (header `SP2E01`, all `sys/` files and `files/` present; hashes in reports/20261229-p0.4-sp2e01-intake.md). P0.5 is done: general infrastructure is pinned in THIRD-PARTY.md with confirmed licences (Wiicompiled `0978434` GPL-3.0, its aurora submodule `patchzyy/aurora-wiicompiled` `d07b6c4` MIT, Dawn, SDL3, OpenXR-SDK 1.1.67, Jolt Physics, meshoptimizer, libdatachannel, libjuice, plus Dolphin, dtk and NUSDownloader); nothing is vendored. P0.6 is done: the Windows setup builder skeleton exists under `setup/` (.NET 8 SDK 8.0.428 installed with `dotnet-install.ps1` in the user profile `dotnet8` folder; Avalonia 11.3.24; 26 core tests pass; `--verify-tools` verified the pinned `dtk` 1.9.1 download; the window was not opened). P0.7 is done: the OpenXR hello VR target exists under `app/` (OpenXR-SDK fetched at its pin during the build; Windows x64 D3D11 target; Android arm64 Vulkan NativeActivity shell; Android SDK/NDK and Meta XR Simulator 210.0 installed on this PC and listed in AGENTS.md). The Windows target ran 120 frames under Meta XR Simulator 210.0 (1680x1760 per eye, Touch grip poses valid, exit 0; start the simulator with `npx metavr@latest xrsim app launch --app-path <...>\MetaXRSimulator.exe` and set `XR_RUNTIME_JSON` to its `meta_openxr_simulator.json`). The Quest shell APK built, was aligned and v3 debug-signed (`python app/android/build_apk.py --sdk <Android SDK>`) to `dist/android/wuhu-hello-vr-debug.apk`, but was not installed or run on a Quest. There is no game runtime, game profile, free roam or online yet. Add the `dotnet8` folder in the user profile to PATH for .NET commands; no SDK was on PATH before it. The owner has no Quest or Wii U until 4 January, but the simulator covers PC functional VR checks. On 2026-12-30 the owner said to keep working on PC-only work while P0.8 waits for the Quest. P1.1 is done: own tool `tools/analyze_exec.py`; both game executables hashed and parsed (entry point `0x80006310`), address-based function maps via pinned dtk (14,528 named functions in Wii Sports, 33,813 in Resort), static scene/object reference lists; no `RFLRes01.arc`/`RFL_Res.dat` in the extracted folder; see reports/20261230-p1.1-sp2e01-executables.md. Function maps and object/scene lists stay in the gitignored `local/analysis/`.

Your exact first task: if the Quest is available, do P0.8 in docs/roadmap.md (blocked on Quest access): Real Wii Remote Classic Bluetooth HID spike on Quest 3S. If the Quest is still away, do only the PC-side part of P1.2 in docs/roadmap.md: build the pinned Wiicompiled runtime and aurora/Dawn on the PC and check how far the two game profiles can go without the Quest. Do not claim on-device results.
1. git pull --ff-only.
2. Run the safety net above on the unmodified tree. Record exact commands and results. If a dependency is missing, install it on this PC and say what you installed.
3. Work only on what the chosen roadmap task asks for; read docs/roadmap.md and docs/architecture.md first. P0.8 needs the Quest 3S for the Android Bluetooth layer (the simulator only supplies simulated Touch controllers): spike whether a Quest app can open raw Classic Bluetooth HID/L2CAP access to a real Wii Remote, including Nunchuk and MotionPlus data; if raw HID is blocked, document a contingency before input work depends on it. Without the Quest, P1.2 PC-side work only: the pinned Wiicompiled runtime and aurora/Dawn are not built yet; building them and checking what runs on the PC is in scope, on-device boot is not.
4. Write reports/YYYYMMDD-<task>-<topic>.md with: base commit, commands run, what was built or checked, anything failed or skipped, and what is still unknown.
5. Never commit the disc, vWii files, keystores or local paths the owner has not chosen to record.
6. Update the matching docs, docs/state.md, docs/roadmap.md (mark P0.8 done when it is verified) and docs/reports.md.
7. Commit the report, code and doc updates in one commit with a short imperative message. The owner allows pushing to the repo when needed.

How to commit generated reports: text Markdown only under reports/, named YYYYMMDD-<task>-<topic>.md, committed with the task's docs update. Raw logs, captures, APKs, ROMs and dumps stay out of git.

Non-optional rules:
- Pull before touching anything.
- Prove the unmodified case with the safety net before changing anything, and run it again after.
- Docs are part of every change and every finished task: update the matching doc in docs/ in the same commit. A finished task is not done until docs/state.md and docs/roadmap.md say so.
- Work in docs/roadmap.md order; do not build ahead.
- Never invent facts; mark unknowns as Unknown and say where you saw them.
- No code, maps, hooks or configs copied from ViiSportsResort, sports-collection-nx, SportsRecomp, ResortRecomp or similar game-specific recomp projects. General Wii infrastructure is allowed (docs/clean-room.md).
- No ROMs, translated game code, cooked assets, build artefacts, secrets or raw logs in git.
- Say exactly what you actually ran and what you could not run. A finished task is recorded in docs/roadmap.md; the owner ticks it in the app separately.
```
