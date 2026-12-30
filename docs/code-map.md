# Code map

Every tracked code module, script, test and workflow. No game runtime, game profiles, renderer for games, free roam or online transport exists yet.

| Path | Purpose | Status |
| --- | --- | --- |
| `core/CMakeLists.txt` | Builds static library `wuhu_core` and test binary `wuhu_core_tests`; registers CTest target. | built and tested in CI on Linux and Windows (run #4) |
| `core/include/wuhu/input/wiimote_state.h` | Canonical Wii input types, button bits, wire size and serialization API. | implemented; unit tests passed in CI run #1 |
| `core/src/input/wiimote_state.cpp` | 48-byte little-endian serializer, FNV-1a checksum, validator. | implemented; unit tests defined |
| `core/include/wuhu/input/wiimote_report.h` | API for parsing HID input reports and building LED/rumble, data-report and pairing PIN values. | implemented; unit tests defined |
| `core/src/input/wiimote_report.cpp` | Core button and accelerometer-high-byte parsing for reports `0x30`-`0x37`; Nunchuk/MotionPlus/IR payloads not decoded. | partial; unit tests defined |
| `core/include/wuhu/input/quest_mapping.h` | Quest Touch hand sample, mapping settings and canonical frame mapping API. | implemented; unit tests defined |
| `core/src/input/quest_mapping.cpp` | Single-Wiimote and Wiimote+Nunchuk mapping, left-handed swap, pointer mapping, approximate motion scaling. | implemented; unverified on a headset |
| `core/include/wuhu/vr/comfort.h` | Snap-turn settings and state API. | implemented; unit tests defined |
| `core/src/vr/comfort.cpp` | Latching snap-turn state with press/release thresholds. | implemented; unit tests defined |
| `core/include/wuhu/net/codec.h` | Protocol version and room-code API. | implemented; unit tests defined |
| `core/src/net/codec.cpp` | Six-character room code encode/decode. No transport. | implemented; unit tests defined |
| `core/tests/test_harness.h` | Minimal `CHECK` / `CHECK_NEAR` macros and shared failure counter. | test support code |
| `core/tests/test_main.cpp` | Runs the test suites and returns non-zero on failure. | test support code |
| `core/tests/core_tests.cpp` | Unit tests for frame round-trip/checksum/validation, report parsing, LED/report/pairing helpers, Quest mapping, snap turn and room codes. | passed in CI on Linux and Windows (run #4) |
| `tools/__init__.py` | Marks `tools` as a Python package for tests. | support file |
| `tools/check_repo.py` | Verifies required files, required doc sections, roadmap closing line and absence of artefact-like files; skips build output and gitignored local data folders (`local/`, `private/`, `data/`, `roms/`, `disc/`, `dumps/`, `extracted/`). | passed in CI on Linux and Windows; passed locally with P0.7 |
| `tools/validate_disc.py` | Validates an extracted `SP2E01` disc folder (root or one nested folder): reads `sys/boot.bin` header, checks ID/magic, reports layout items and hashes system files. No image or archive parsing. | passed in CI run #6 and on the owner's Windows PC; accepted the real extracted `SP2E01` folder (`P0.4` report) |
| `tools/analyze_exec.py` | Own SP2E01 executable analysis: DOL header (entry point, BSS, sections), SHA-256/SHA-1/MD5/CRC32, printable strings, scene folder and model/archive references, and an address-based function map via the pinned dtk `dol split`. Writes `summary.json`, `functions.tsv`, `scenes.txt`, `object_refs.txt` to `--out` (default `local/analysis/<name>`, gitignored). | ran on both real game DOLs on the owner's PC (`P1.1`) |
| `tools/tests/__init__.py` | Marks the tool tests package. | support file |
| `tools/tests/test_check_repo.py` | Checks that the current repo passes, that a missing-doc fixture fails, and that local-folder keystores are skipped while root keystores are flagged. | passed locally (P0.7, P1.1) |
| `tools/tests/test_analyze_exec.py` | Synthetic DOL tests: header parsing, hashes, strings, scene discovery with/without a `files/` root, object refs, dtk asm label parsing and CLI paths. | passed locally (26 tool tests with P1.1) |
| `tools/tests/test_validate_disc.py` | Synthetic extracted-folder tests: accepted/rejected IDs, magic, nested root, missing files, file input and CLI exit codes. | passed in CI run #6 on Linux and Windows |
| `setup/WuhuSportsVR.Setup.sln` | Solution for the setup builder skeleton: `Setup.Core`, `Setup.App`, `Setup.Core.Tests` (all `net8.0`). | built and tested on the owner's Windows PC (`P0.6`) |
| `setup/pins/tools.json` | Pinned setup tool downloads: id, name, version, https URL, SHA-256, size, licence, role. One entry (`dtk` 1.9.1, Windows x64). | verified by download on the owner's PC (`P0.6`) |
| `setup/src/Setup.Core/PinManifest.cs` | Loads `tools.json`, validates schema version 1, unique ids, https URLs, 64-hex SHA-256, positive sizes. | unit tests passed (26 total) |
| `setup/src/Setup.Core/ToolCache.cs` | Maps pins to `.tools/setup/<id>/<version>/<file>`, checks size/SHA-256, downloads to `.part`, deletes mismatches, reports Missing/Verified/Corrupt. | unit tests passed; real `dtk` download verified |
| `setup/src/Setup.Core/KeystorePolicy.cs` | Validates keystore path/alias/passwords (outside repo, `.jks`/`.keystore`, no line breaks) and writes `keystore.properties` only to `local/android/`. | unit tests passed; no real keystore used |
| `setup/src/Setup.App/Program.cs`, `App.axaml*`, `MainWindow.axaml*` | Avalonia 11.3.24 window shell: tool list, check/download buttons, keystore fields, log. Headless `--verify-tools` path. | builds; window not opened or viewed |
| `setup/tests/Setup.Core.Tests/*.cs` | xUnit tests for manifest, cache, downloader and keystore rules. | 26/26 passed locally |
| `app/CMakeLists.txt` | Fetches OpenXR-SDK at the pinned commit (FetchContent) and builds `wuhu_hello_vr` on Windows or `libmain.so` on Android; adds `WINAPI_PARTITION_SYSTEM=1` for MinGW. | built locally on Windows (MinGW) and Android (NDK clang); CI `vr` job added |
| `app/src/platform.h` | Platform graphics interface, instance extensions and `LogLine` hook. | implemented |
| `app/src/hello_vr.h`, `app/src/hello_vr.cpp` | OpenXR instance, stereo swapchains, local space, Touch/simple controller actions, frame loop and log lines. | ran 120 frames under Meta XR Simulator 210.0; not run on Quest |
| `app/src/main_win32.cpp` | Windows command-line entry (`--frames`, `--log-every`, `--timeout-seconds`, `--help`) and stdout logging. | built and run |
| `app/src/main_android.cpp` | NativeActivity `android_main`: JNI application context, `xrInitializeLoaderKHR`, Android event polling, logcat logging. | compiled into `libmain.so`; not run on Quest |
| `app/src/gfx_win32_d3d11.cpp` | D3D11 device through `XR_KHR_D3D11_enable`, render-target views per swapchain image, per-eye clear. | ran in simulator |
| `app/src/gfx_android_vulkan.cpp` | Vulkan instance/device through `XR_KHR_vulkan_enable`, swapchain image memory, render-pass clear. | compiled into `libmain.so`; not run on Quest |
| `app/android/AndroidManifest.xml` | Quest NativeActivity manifest (`com.wuhusportsvr.hello`, versionCode 1, minSdk 29, targetSdk 36, `vr.headtracking`, OpenXR HMD category). | linked into the APK |
| `app/android/build_apk.py` | CMake/NDK build, `aapt2 link`, add native libs, `zipalign -P 16 4`, `apksigner` sign/verify; debug keystore under `.tools/android/`. | built and verified `dist/android/wuhu-hello-vr-debug.apk` (not run on Quest) |
| `.github/workflows/ci.yml` | CI on `ubuntu-latest` and `windows-latest`: core CMake build and CTest, Python tool tests, repo check; `setup` job on `windows-latest` with .NET 8; `vr` job (Windows x64, MSVC) builds `app/` and runs `--help`. No ROM. | run #10 passed `core`, `tools`, `windows`, `setup`; run #12 passed all five jobs including `vr` |
| `reports/README.md` | Report naming and content rules. | documentation |

## Known

- This table covers all code files in the repository. Files under `reports/` are documentation, not code.
- `core/` has no third-party code and no platform or GPU dependency.
- CI run #1 on commit `909fd32` passed on Linux (core build/CTest, tool tests, repo check).
- CI run #4 on commit `caf1f7a` passed on both Linux and a GitHub-hosted `windows-latest` runner (MSVC core build/CTest, tool tests, repo check).
- CI run #6 on commit `480082f` passed after switching the validator to extracted folders (42s).
- `setup/` was built and its 26 core tests passed on the owner's Windows PC with .NET SDK 8.0.428 (`P0.6`); the Avalonia window was not opened.
- `P0.7`: the 15 Python tool tests, core tests (1/1) and setup tests (26/26) passed locally. `app/` built with MinGW (`wuhu_hello_vr.exe`) and NDK 30 (`libmain.so` + `libopenxr_loader.so`, packaged into `dist/android/wuhu-hello-vr-debug.apk`). The Windows target ran 120 frames under Meta XR Simulator 210.0.
- `P1.1`: the 26 Python tool tests (including 11 new analyzer tests), repo check, core tests (1/1) and setup tests (26/26) passed locally. `tools/analyze_exec.py` ran on both real game DOLs with the pinned dtk 1.9.1; the maps and lists went to `local/analysis/` and are not tracked.

## Unknown

- The core build on the owner's PC used MinGW-w64 GCC 16.2.0 with `-G "MinGW Makefiles"`; MSVC was not run locally (only on the GitHub-hosted runner).
- The per-step CI logs were not opened; only the run summaries were seen.
- The `setup` CI job passed in run #10; the `vr` CI job (MSVC build of `app/` and `--help`) passed in run #12 (summary only; step logs not opened).
- The setup builder window has not been viewed or clicked; only build, core tests and `--verify-tools` were run.
- The Android shell (`main_android.cpp`, `gfx_android_vulkan.cpp`) is only compiled and packaged; it has not been installed or run on a Quest.
