# Code map

Every tracked code module, script, test and workflow. No game runtime, Quest shell, VR layer, free roam, online transport or setup builder exists yet.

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
| `tools/check_repo.py` | Verifies required files, required doc sections, roadmap closing line and absence of artefact-like files. | passed in CI on Linux and Windows |
| `tools/validate_disc.py` | Validates an extracted `SP2E01` disc folder (root or one nested folder): reads `sys/boot.bin` header, checks ID/magic, reports layout items and hashes system files. No image or archive parsing. | passed in CI run #6 and on the owner's Windows PC; accepted the real extracted `SP2E01` folder (`P0.4` report) |
| `tools/tests/__init__.py` | Marks the tool tests package. | support file |
| `tools/tests/test_check_repo.py` | Checks that the current repo passes and that a missing-doc fixture fails. | passed in CI on Linux and Windows |
| `tools/tests/test_validate_disc.py` | Synthetic extracted-folder tests: accepted/rejected IDs, magic, nested root, missing files, file input and CLI exit codes. | passed in CI run #6 on Linux and Windows |
| `setup/WuhuSportsVR.Setup.sln` | Solution for the setup builder skeleton: `Setup.Core`, `Setup.App`, `Setup.Core.Tests` (all `net8.0`). | built and tested on the owner's Windows PC (`P0.6`) |
| `setup/pins/tools.json` | Pinned setup tool downloads: id, name, version, https URL, SHA-256, size, licence, role. One entry (`dtk` 1.9.1, Windows x64). | verified by download on the owner's PC (`P0.6`) |
| `setup/src/Setup.Core/PinManifest.cs` | Loads `tools.json`, validates schema version 1, unique ids, https URLs, 64-hex SHA-256, positive sizes. | unit tests passed (26 total) |
| `setup/src/Setup.Core/ToolCache.cs` | Maps pins to `.tools/setup/<id>/<version>/<file>`, checks size/SHA-256, downloads to `.part`, deletes mismatches, reports Missing/Verified/Corrupt. | unit tests passed; real `dtk` download verified |
| `setup/src/Setup.Core/KeystorePolicy.cs` | Validates keystore path/alias/passwords (outside repo, `.jks`/`.keystore`, no line breaks) and writes `keystore.properties` only to `local/android/`. | unit tests passed; no real keystore used |
| `setup/src/Setup.App/Program.cs`, `App.axaml*`, `MainWindow.axaml*` | Avalonia 11.3.24 window shell: tool list, check/download buttons, keystore fields, log. Headless `--verify-tools` path. | builds; window not opened or viewed |
| `setup/tests/Setup.Core.Tests/*.cs` | xUnit tests for manifest, cache, downloader and keystore rules. | 26/26 passed locally |
| `.github/workflows/ci.yml` | CI on `ubuntu-latest` and `windows-latest`: core CMake build and CTest, Python tool tests, repo check; `setup` job on `windows-latest` with .NET 8. No ROM. | Linux/Windows jobs passed (runs #4 and #6); setup job not yet run in CI |
| `reports/README.md` | Report naming and content rules. | documentation |

## Known

- This table covers all code files in the repository. Files under `reports/` are documentation, not code.
- `core/` has no third-party code and no platform or GPU dependency.
- CI run #1 on commit `909fd32` passed on Linux (core build/CTest, tool tests, repo check).
- CI run #4 on commit `caf1f7a` passed on both Linux and a GitHub-hosted `windows-latest` runner (MSVC core build/CTest, tool tests, repo check).
- CI run #6 on commit `480082f` passed after switching the validator to extracted folders (42s).
- `setup/` was built and its 26 core tests passed on the owner's Windows PC with .NET SDK 8.0.428 (`P0.6`); the Avalonia window was not opened.

## Unknown

- The core build on the owner's PC used MinGW-w64 GCC 16.2.0 with `-G "MinGW Makefiles"`; MSVC was not run locally (only on the GitHub-hosted runner).
- The per-step CI logs were not opened; only the run summaries were seen.
- The `setup` CI job has not run yet (added in `P0.6`).
- The setup builder window has not been viewed or clicked; only build, core tests and `--verify-tools` were run.
