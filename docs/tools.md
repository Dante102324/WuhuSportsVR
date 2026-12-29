# Tools and commands

Setup and test commands are in [README.md](../README.md#quick-start-no-rom-needed). This page describes what each tool does and its limits.

## `tools/validate_disc.py`

Extracted disc folder validator and system-file hasher for the owner's `SP2E01` dump.

```text
python tools/validate_disc.py <folder> [--json] [--skip-hash]
```

- Accepts an extracted disc folder in the Dolphin/wit FST layout: `sys/boot.bin`, `sys/main.dol`, `sys/fst.bin`, `sys/bi2.bin`, `sys/apploader.img` and `files/`. It also accepts a wrapper folder with exactly one immediate child that contains `sys/boot.bin`.
- Reads the first `0x20` bytes of `sys/boot.bin`: game ID at `0x00`-`0x05`, disc number at `0x06`, revision at `0x07`, Wii magic `5d 1c 9e a3` at `0x18`-`0x1b`.
- Accepted when game ID is exactly `SP2E01` and the magic matches. It also reports present/missing layout items separately, so a missing `sys/main.dol` is visible even if the header passes.
- Hashes existing files among `sys/boot.bin`, `sys/main.dol`, `sys/fst.bin`, `sys/bi2.bin` and `sys/apploader.img` unless `--skip-hash` is given.
- Exit code `0` = accepted, `2` = read but rejected, `1` = input error (not a folder, no `sys/boot.bin`, unreadable).
- Does not read game files under `files/`, does not unpack archives, and does not read `.wbfs`, `.iso`, `.rvz` or other image/container files. The dump must already be extracted.

## `tools/check_repo.py`

```text
python tools/check_repo.py
```

Checks that required root/docs files exist, factual docs contain `## Known` and `## Unknown`, `docs/state.md` has its required sections, the roadmap has its closing task-panel line, and no ROM/artefact/secret-like files are sitting in the working tree. It does not replace code tests.

## Python tool tests

`tools/tests/` contains `unittest` cases for the two tools. They use synthetic data and extracted-folder fixtures, and need no ROM. CI runs them from the repository root.

## Core tests

`core/` builds `wuhu_core_tests`; CTest runs the same binary. Tests cover input frame wire round-trip and validation, report parsing and output helpers, pairing PIN reversal, Quest mapping modes, snap turn latching and room codes.

## Setup builder skeleton (`setup/`)

Windows x64 .NET 8 solution with an Avalonia 11.3.24 window (`Setup.App`), a UI-free library (`Setup.Core`) and xUnit tests. Commands are in the [README](../README.md#quick-start-no-rom-needed).

- `setup/pins/tools.json` lists pinned downloads: id, name, version, https URL, SHA-256, size in bytes, licence and role. Schema version is 1. One entry exists: `dtk` 1.9.1 for Windows x64 from the `encounter/decomp-toolkit` v1.9.1 release (Apache-2.0 OR MIT).
- `ToolCache` puts each download under `.tools/setup/<id>/<version>/<file>` (`.tools/` is gitignored), reports `Missing`, `Verified` or `Corrupt`, downloads to a `.part` file, checks size and SHA-256, deletes a mismatch and moves verified files into place.
- `--verify-tools [--pins <path>] [--cache <dir>]` on the app runs the check and download without opening a window: exit 0 if every pin is `Verified`, 2 if any is `Corrupt`, 1 if the pins file cannot be loaded.
- Keystore handling: the builder validates a `.jks`/`.keystore` path (must exist, non-empty, outside the repository), alias, store password and key password, rejects line breaks, and writes Android `keystore.properties` text only to `local/android/keystore.properties` (gitignored through `local/`). It does not create, read into, or sign with a keystore yet.
- The Avalonia window has tool list, Check tools, Download missing tools, keystore fields and buttons, and a log box. The window has not been opened or viewed yet.

## Meta XR Simulator (planned PC dev loop)

Not a repo tool and not set up yet. Meta's Windows download page describes Meta XR Simulator (version 210.0 when checked) as a lightweight OpenXR runtime that simulates Meta VR devices at the OpenXR API level. Meta's setup notes say native OpenXR desktop builds can run under it, with simulated head tracking and Quest Touch controller input from keyboard and mouse.

- `P0.7` adds a Windows OpenXR build target so the app can be tried without a headset.
- Useful before 4 January for functional checks of menus, input mapping, stereo output and the free-roam scene.
- Not a Quest emulator: it does not run the Android APK, Quest OS, Android Bluetooth HID, or give valid Quest frame-rate, thermal or foveation results. Simulator input and shader results can differ from device.
- Official pages: `https://developers.meta.com/vr/downloads/package/meta-xr-simulator-windows/` and Meta's "Meta XR Simulator" skill in `meta-quest/agentic-tools`.

## Known

- Tool flags and exit codes above match the code in `tools/`.
- `validate_disc.py` uses only the Python standard library.
- `.github/workflows/ci.yml` runs the core and tool checks on `ubuntu-latest` and `windows-latest`. The Windows job passed in CI run #4; the extracted-folder validator tests passed on both platforms in run #6 (GitHub-hosted runners only; the owner's PC has not run them).
- Meta XR Simulator facts above come from Meta's download page and Meta's public setup notes; the simulator has not been installed or run for this project.

## Unknown

- Exact install path, runtime activation method and OpenXR startup flags on the owner's PC.
- Whether window simulator input works with our OpenXR action bindings without extra configuration.
- The owner's local Windows PC ran the safety net on 2026-12-29 with MinGW-w64 GCC 16.2.0 and CMake 4.5.2 (`-G "MinGW Makefiles"`); no MSVC is installed there.
- `tools/validate_disc.py` accepted the owner's real extracted `SP2E01` folder (`DATA/sys/boot.bin`, all layout items present); see `reports/20261229-p0.4-sp2e01-intake.md`.
- Only the setup builder skeleton exists (`P0.6`): pinned downloads, SHA-256 cache and keystore checks. Android build scripts, APK signing and device commands do not exist yet.
- `--verify-tools` downloaded and verified the pinned `dtk` 1.9.1 on the owner's PC (SHA-256 matched the pin; second run used the cache).
- The setup builder window has not been opened or viewed.
- No APK build commands exist yet; the setup builder does not yet download .NET, LLVM or Android SDK/NDK.
