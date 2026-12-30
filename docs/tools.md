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

Checks that required root/docs files exist, factual docs contain `## Known` and `## Unknown`, `docs/state.md` has its required sections, the roadmap has its closing task-panel line, and no ROM/artefact/secret-like files are sitting in the working tree. It skips build output folders and the gitignored local data folders (`local/`, `private/`, `data/`, `roms/`, `disc/`, `dumps/`, `extracted/`). It does not replace code tests.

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

## OpenXR hello VR target (`app/`)

`app/` builds the original C++20 OpenXR hello VR target. The same frame loop runs on two platform targets:

- Windows x64 (`wuhu_hello_vr.exe`, D3D11 through `XR_KHR_D3D11_enable`) for Meta XR Simulator. Flags: `--frames N` (0 = run until the runtime ends the session), `--log-every N` (default 72), `--timeout-seconds N` (0 = none), `--help`. Exit 0 on an orderly exit; 1 on OpenXR/platform failure or timeout; 2 on a bad argument.
- Android arm64 (`libmain.so` with `libopenxr_loader.so`, Vulkan through `XR_KHR_vulkan_enable`, `android.app.NativeActivity` shell) for Quest. No Java/Kotlin code yet.

CMake fetches OpenXR-SDK at the pinned commit into the build tree (`-DFETCHCONTENT_SOURCE_DIR_OPENXR_SDK=<path>` reuses a local checkout). The app logs runtime, system, blend mode, swapchain formats, eye swapchain sizes, session state changes, head pose, left/right grip pose validity and trigger values.

## Quest shell APK (`app/android/build_apk.py`)

```text
python app/android/build_apk.py --sdk <ANDROID_SDK> [--ndk <dir>] [--build-tools <dir>] [--api 36]
    [--build-dir build/android] [--out-dir dist/android] [--name wuhu-hello-vr-debug.apk]
    [--generator <cmake generator>] [--openxr-sdk <dir>]
    [--keystore <file> --ks-pass <pass> --key-alias <alias> [--key-pass <pass>]]
```

- Builds `libmain.so` and `libopenxr_loader.so` for `arm64-v8a` with CMake and the NDK toolchain (`ANDROID_PLATFORM=android-29`), links `app/android/AndroidManifest.xml` with `aapt2`, adds both libraries uncompressed, aligns with `zipalign -f -P 16 4` and signs/verifies with `apksigner`.
- Without `--keystore`, it generates a disposable debug keystore under `.tools/android/debug.keystore` (gitignored) and signs with alias `androiddebugkey`, passwords `android`. The script finds `keytool` on PATH, in `JAVA_HOME` or in standard JDK folders.
- Output goes to `dist/android/` (gitignored). The APK has not been installed or run on a Quest; do not share it.

## Meta XR Simulator (PC dev loop)

Installed on the owner's PC in `P0.7`: Meta XR Simulator 210.0, downloaded from Meta's Windows download page as an MSI and extracted with `msiexec /a` into the user-profile folder listed in `AGENTS.md` (not installed system-wide). The bundled Windows App Runtime 1.5 `Main` and `DDLM` MSIX packages must be added for the current user with `Add-AppxPackage`; without them the frontend shows "This application could not be started" and logs "Timeout exceeded waiting for critical components to be ready".

- Start the frontend with `npx --yes metavr@latest xrsim app launch --app-path <...>\MetaXRSimulator.exe --wait-timeout 40`; it listens on `127.0.0.1:33794` and `[::1]:33794`. Stop it with `npx --yes metavr@latest xrsim app quit`. `metavr` is Meta's CLI fetched with `npx`; it is not a project dependency.
- Run the hello VR target with `XR_RUNTIME_JSON=<simulator>\meta_openxr_simulator.json build/app/wuhu_hello_vr.exe --frames 120 --timeout-seconds 60 --log-every 30`. `XR_RUNTIME_JSON` selects the runtime for that process only; the HKLM `ActiveRuntime` registry value is not changed and the simulator's `activate_simulator.ps1` (needs admin) was not used.
- Simulator 210.0 presents `Meta Quest 3` (vendor 10291), blend modes `OPAQUE` and `ALPHA_BLEND`, and D3D11 swapchains at 1680x1760 per eye for this app.
- Not a Quest emulator: it does not run the Android APK, Quest OS, Android Bluetooth HID, or give valid Quest frame-rate, thermal or foveation results. Simulator input and shader results can differ from device.
- Official pages: `https://developers.meta.com/vr/downloads/package/meta-xr-simulator-windows/` and Meta's "Meta XR Simulator" skill in `meta-quest/agentic-tools`.

## Known

- Tool flags and exit codes above match the code in `tools/`.
- `validate_disc.py` uses only the Python standard library.
- `.github/workflows/ci.yml` runs the core and tool checks on `ubuntu-latest` and `windows-latest`, the setup builder job on `windows-latest`, and a `vr` job on `windows-latest` that builds `app/` with MSVC and runs `--help`.
- The owner's local Windows PC ran the safety net with MinGW-w64 GCC 16.2.0 and CMake 4.5.2 (`-G "MinGW Makefiles"`); no MSVC is installed there. On 2026-12-30 (base `ff5ca31`) the 15 Python tool tests, repo check, core tests (1/1) and setup tests (26/26) passed.
- `tools/validate_disc.py` accepted the owner's real extracted `SP2E01` folder (`DATA/sys/boot.bin`, all layout items present); see `reports/20261229-p0.4-sp2e01-intake.md`.
- Setup builder (`P0.6`): pinned downloads, SHA-256 cache and keystore checks; `--verify-tools` downloaded and verified the pinned `dtk` 1.9.1 on the owner's PC. The window has not been opened or viewed.
- `app/` built with MinGW (`wuhu_hello_vr.exe`, also from a fresh FetchContent checkout of OpenXR-SDK) and with NDK 30 (APK built, aligned, v3 debug-signed). The Windows target ran 120 frames under Meta XR Simulator 210.0 with D3D11 and valid Touch grip poses; see `reports/20261230-p0.7-openxr-hello-vr.md`.
- GitHub Actions run #12 on commit `4931a6b` (`P0.7`) passed all five jobs: `core`, `tools`, `windows`, `setup` and the new `vr` job (MSVC build of `app/` and `wuhu_hello_vr.exe --help`); step logs were not opened.

## Unknown

- Whether the Quest shell APK starts on a Quest 3S; it was not installed or run. No Android emulator or device commands exist or were tested.
- Whether the Touch trigger float reads correctly in the simulator and whether the simulator's rendered stereo image matches the cleared eye colors; not checked (the app log was the only check).
- System-wide simulator activation (registry `ActiveRuntime`) and the `activate_simulator.ps1` script were not used; whether they work as documented is unverified.
- The setup builder does not yet download .NET, LLVM or the Android SDK/NDK; those tools were installed manually on the PC.
