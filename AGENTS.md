# AGENTS.md

Read this file first, then [docs/state.md](docs/state.md) and [docs/README.md](docs/README.md).

## What this project is

Wuhu Sports VR is a clean-room, standalone Meta Quest 3S app that recompiles Wii Sports and Wii Sports Resort from the user's own US combo disc (`SP2E01`). The target experience is native-resolution stereoscopic VR with first-person sport modes, offline Wuhu Island free roam, real Wii Remote and Quest Touch controls, and online play later. Right now only the foundation exists; [docs/state.md](docs/state.md) is authoritative.

## The rules

1. **Pull before touching anything.** Run `git pull --ff-only` before reading state or editing. If the tree is dirty or diverged, stop and resolve that first; never work on a stale tree.
2. **Docs are part of every change and every finished task.** Any commit that changes code, behaviour, data, tools or the plan updates the matching doc in `docs/` in the same commit. When a task is finished, every doc it touched is updated before the commit that closes it. This binds every agent alike, the ones with a shell and the one without. Use the table in [docs/README.md](docs/README.md).
3. **Prove the unmodified case before changing anything.** The safety net is: core unit tests via CMake/CTest (`wuhu_core_tests`), Python tool tests (`tools/tests`), `tools/check_repo.py`, the round-trip tests for input frames and room codes, and disc validation. Run the README quick start before your first edit and again after it. Agents without a shell must say a check was not run instead of implying it passed.
4. **Never invent facts.** If something cannot be confirmed, record it as `Unknown` and say where it was seen (file, log, command or device). Do not fill gaps with guesses; label a guess as `Guess:`.
5. **Build artefacts, dumps, secrets and local data stay out of git.** `.gitignore` covers build output (`build/`, `out/`, `dist/`, object files, APKs), Android/Gradle and .NET output, IDE files, ROMs and dumps (`*.iso`, `*.rvz`, `*.wbfs`, `*.wia`, `*.gcz`, `*.dol`, `*.rel`, `*.brres`, `*.pul`), extracted discs, vWii/Mii/font inputs, `local/`, `private/`, `data/`, keystores and keys (`*.keystore`, `*.jks`, `*.p12`, `*.pem`, `*.key`, `.env*`), tool caches and logs.
6. **Work in plan/roadmap order; do not build ahead.** The task order and statuses are in [docs/roadmap.md](docs/roadmap.md). Finish the current task, update the docs, then move to the next pending one.
7. **Project-specific constraints.** Clean-room: do not copy code, address maps, hook lists, configs or assets from game-specific recomp projects (ViiSportsResort, sports-collection-nx, SportsRecomp, ResortRecomp, ResortCompiled and similar). General Wii infrastructure (Wiicompiled, aurora, Dawn, SDL3, OpenXR and similar) is allowed; see [docs/clean-room.md](docs/clean-room.md). Code is GPL-3.0. Builds are personal: never commit or share ROMs, translated game code, cooked Nintendo assets or a built APK. `SP2E01` is the only supported disc for now. Target is standalone Quest 3S, 72 Hz guaranteed (90 Hz optional), with no PC needed during play.
8. **Leave the repo ready for the next agent.** Finish by updating [docs/state.md](docs/state.md) and [docs/roadmap.md](docs/roadmap.md), add a report if verification produced one, commit, and say exactly what you ran and what you could not run.

## Layout

```text
AGENTS.md, CLAUDE.md, README.md, LICENSE, THIRD-PARTY.md   entry points, rules, licence, dependency record
core/        original C++20 library and tests (input, comfort, room codes)
app/         OpenXR hello VR target (Windows D3D11, Android Vulkan NativeActivity shell) and APK build script
tools/       Python repo checks, extracted disc folder validator, tests
docs/        state, roadmap, architecture, formats, code map, tools, data, clean-room rules, reports, handoff
reports/     curated text verification reports (no raw logs or binaries)
.github/     CI workflow for core tests, tool tests and repo check
```

## On my PC

Filled in by the owner or a PC agent. Unfilled entries stay as placeholders; ask the owner on the PC.

| What | Path |
| --- | --- |
| Repo clone on the Windows PC | `C:\Users\dante\.config\freebuff-desktop\local-projects\359f6e86-9478-476c-a0c0-a41792a96ee7\.repo` (Freebuff workspace clone; the owner can move it) |
| Extracted US combo disc folder (`SP2E01`, from the owner's `.wbfs`; wrapper folder whose `DATA/` child holds `sys/boot.bin` and `files/`; keep outside the repo or under `local/`) | `C:\users\dante\ExtractedROM` |
| vWii FaceLib / Mii export | `<VWII_FACELIB_DIR>` |
| APK signing keystore (once the builder exists) | `<KEYSTORE_PATH>` |
| Android SDK/NDK (`P0.7`, installed manually; `platforms/android-36`, `build-tools/36.0.0`, `ndk/30.0.16248370`) | `C:\Users\dante\Android\Sdk` |
| JDK 27 (`java`, and `keytool` which is not on PATH) | `C:\Program Files\Java\jdk-27.0.1.1\bin` |
| Meta XR Simulator 210.0 (`P0.7`, extracted with `msiexec /a`, not installed system-wide; runtime manifest `meta_openxr_simulator.json`) | `C:\Users\dante\MetaXRSimulator\PFiles\MetaXRSimulator\v210.0` |

If a placeholder is still unfilled, ask the owner for that value on the PC and record it in this file and in [docs/handoff-prompt.md](docs/handoff-prompt.md). Never commit the files themselves.

## Quick start

The README owns the run instructions: [README.md](README.md#quick-start-no-rom-needed). Run the Python tool tests, the repo check, then build `core/` and run `ctest` before changing anything.

## Where things stand

[docs/state.md](docs/state.md) is the single source for what is done, what is open and the next step.

## Before you commit

- [ ] Pulled with `--ff-only`; changes are scoped to the current roadmap task.
- [ ] Safety net run before and after; results and any unrun check stated plainly.
- [ ] Matching docs updated in `docs/` per the table in [docs/README.md](docs/README.md).
- [ ] `docs/state.md` and `docs/roadmap.md` match reality; roadmap says task is done, owner ticks the app panel.
- [ ] Report added under `reports/` if verification produced results; no raw logs, captures, ROMs or secrets.
- [ ] `python tools/check_repo.py` passes; tests pass.
- [ ] Commit message is short and imperative; no signatures or tool attributions.
