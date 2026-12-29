# Wuhu Sports VR

A clean-room, standalone Meta Quest 3S recompilation of **Wii Sports** and **Wii Sports Resort**, built from the user's own US combo disc (`SP2E01`). The planned app includes native-resolution stereoscopic VR, first-person sport modes, offline Wuhu Island free roam, and online play later.

**Status: foundation only.** There is no runnable Quest app yet. The C++ core, repo tools, tests and CI workflow exist; the runtime, game profiles, VR layer, free roam, online and setup builder are still to be built.

Game-specific work is original to this repository. General Wii infrastructure (Wiicompiled, aurora, Dawn and similar libraries) is allowed; see [docs/clean-room.md](docs/clean-room.md) and [THIRD-PARTY.md](THIRD-PARTY.md). No game code, assets or ROMs are in this repository.

## Docs

Read in this order:

1. [AGENTS.md](AGENTS.md) - rules, layout and PC placeholders for every agent.
2. [docs/state.md](docs/state.md) - where the project stands and the next step.
3. [docs/README.md](docs/README.md) - doc index and the change-to-doc map.
4. [docs/roadmap.md](docs/roadmap.md) - tasks in order.

## Quick start (no ROM needed)

Requirements: CMake 3.20+, a C++20 compiler, Python 3.10+.

```sh
python3 -m unittest discover -s tools/tests -t . -v
python3 tools/check_repo.py

cmake -S core -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core
ctest --test-dir build/core --output-on-failure
```

On Windows, use `python` instead of `python3` where needed. If no MSVC toolchain is installed, install MinGW-w64 and pass `-G "MinGW Makefiles"` to the CMake configure command. CI runs the same checks in `.github/workflows/ci.yml`.

To inspect your extracted disc folder (`SP2E01` WBFS dump unpacked into the Dolphin/wit FST layout with `sys/boot.bin` and `files/`; header, layout and system-file SHA-256; no archive parsing):

```sh
python3 tools/validate_disc.py "<SP2E01_FOLDER>" --json
```

Setup builder skeleton (Windows, .NET 8 SDK):

```sh
dotnet build setup/WuhuSportsVR.Setup.sln -c Release
dotnet test setup/tests/Setup.Core.Tests/Setup.Core.Tests.csproj -c Release
dotnet run --project setup/src/Setup.App -c Release -- --verify-tools
```

`--verify-tools` downloads the pinned tools listed in `setup/pins/tools.json` into the gitignored `.tools/setup/` folder and checks their size and SHA-256.

## Layout

| Path | Purpose |
| --- | --- |
| `core/` | Original C++20 library and unit tests: Wii input frames, Wiimote report parsing, Quest controller mapping, comfort turning, room codes. |
| `tools/` | Python repo checks, disc header validator, and their tests. |
| `setup/` | Windows setup builder skeleton: .NET 8 Avalonia app, core library, tests and pinned tool list. No APK build yet. |
| `docs/` | Rules, state, architecture, formats, code map, roadmap and handoff material. |
| `reports/` | Curated text verification reports. No raw logs or binary captures. |
| `.github/` | CI for the core tests, tool tests and repo check. |

## Licence

GPL-3.0 (see [LICENSE](LICENSE)) because the planned generic Wii runtime is GPL-3.0. Third-party components and their status are in [THIRD-PARTY.md](THIRD-PARTY.md).
