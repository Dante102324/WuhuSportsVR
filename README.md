# Wuhu Sports VR

A clean-room, standalone Meta Quest 3S recompilation of **Wii Sports** and **Wii Sports Resort**, built from the user's own US combo disc (`SP2E01`). The planned app includes native-resolution stereoscopic VR, first-person sport modes, offline Wuhu Island free roam, and online play later.

**Status: foundation plus an OpenXR hello VR target.** The C++ core, repo tools, setup builder skeleton, a Windows OpenXR hello VR target that runs under Meta XR Simulator, and a Quest app shell APK build exist. There is no game runtime, game profile, free roam or online yet, and the Quest shell has not been run on a Quest.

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

OpenXR hello VR target (`app/`, no ROM needed):

```sh
cmake -S app -B build/app -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build/app
build/app/wuhu_hello_vr.exe --help
```

Omit `-G "MinGW Makefiles"` where MSVC or Ninja is available. The first configure fetches OpenXR-SDK at the pinned commit in `THIRD-PARTY.md`; pass `-DFETCHCONTENT_SOURCE_DIR_OPENXR_SDK=<dir>` to reuse a local checkout. To run it against Meta XR Simulator, start the simulator, point the OpenXR loader at its `meta_openxr_simulator.json` manifest and run a short session:

```sh
XR_RUNTIME_JSON="<simulator>/meta_openxr_simulator.json" build/app/wuhu_hello_vr.exe --frames 120 --timeout-seconds 60 --log-every 30
```

`XR_RUNTIME_JSON` selects the runtime for that process only and does not change the system OpenXR registry.

Quest app shell APK (Android SDK with `platforms/android-36`, `build-tools/36.0.0`, `ndk/30.0.16248370`, and a JDK with `keytool`/`apksigner`):

```sh
python app/android/build_apk.py --sdk "<ANDROID_SDK>"
```

This builds `libmain.so` and `libopenxr_loader.so` for `arm64-v8a`, links the manifest with `aapt2`, aligns the APK and signs it with a disposable debug keystore in `.tools/android/` (or `--keystore`). The APK is written to `dist/android/wuhu-hello-vr-debug.apk`. Do not share the APK; it has not been run on a Quest yet.

## Layout

| Path | Purpose |
| --- | --- |
| `core/` | Original C++20 library and unit tests: Wii input frames, Wiimote report parsing, Quest controller mapping, comfort turning, room codes. |
| `app/` | OpenXR hello VR target: shared OpenXR frame loop, Windows D3D11 backend, Android Vulkan backend and NativeActivity shell, APK build script. No game code. |
| `tools/` | Python repo checks, disc header validator, game executable analyzer, and their tests. |
| `setup/` | Windows setup builder skeleton: .NET 8 Avalonia app, core library, tests and pinned tool list. No APK build yet. |
| `docs/` | Rules, state, architecture, formats, code map, roadmap and handoff material. |
| `reports/` | Curated text verification reports. No raw logs or binary captures. |
| `.github/` | CI for the core tests, tool tests, repo check, setup builder and Windows hello VR build. |

## Licence

GPL-3.0 (see [LICENSE](LICENSE)) because the planned generic Wii runtime is GPL-3.0. Third-party components and their status are in [THIRD-PARTY.md](THIRD-PARTY.md).
