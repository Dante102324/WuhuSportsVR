# Code map

Every tracked code module, script, test and workflow. No game runtime, Quest shell, VR layer, free roam, online transport or setup builder exists yet.

| Path | Purpose | Status |
| --- | --- | --- |
| `core/CMakeLists.txt` | Builds static library `wuhu_core` and test binary `wuhu_core_tests`; registers CTest target. | written; not built in this chat |
| `core/include/wuhu/input/wiimote_state.h` | Canonical Wii input types, button bits, wire size and serialization API. | implemented; unit tests defined |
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
| `core/tests/core_tests.cpp` | Unit tests for frame round-trip/checksum/validation, report parsing, LED/report/pairing helpers, Quest mapping, snap turn and room codes. | written; not run in this chat |
| `tools/__init__.py` | Marks `tools` as a Python package for tests. | support file |
| `tools/check_repo.py` | Verifies required files, required doc sections, roadmap closing line and absence of artefact-like files. | written; not run in this chat |
| `tools/validate_disc.py` | Reads a raw Wii ISO header, checks `SP2E01` and Wii magic, optionally SHA-256 hashes the file, prints text or JSON. No extraction. | written; not run in this chat |
| `tools/tests/__init__.py` | Marks the tool tests package. | support file |
| `tools/tests/test_check_repo.py` | Checks that the current repo passes and that a missing-doc fixture fails. | written; not run in this chat |
| `tools/tests/test_validate_disc.py` | Synthetic-header tests for accepted/rejected IDs, magic and truncation. | written; not run in this chat |
| `.github/workflows/ci.yml` | CI: core CMake build and CTest, Python tool tests, repo check. No ROM. | written; first run not yet observed |
| `reports/README.md` | Report naming and content rules. | documentation |

## Known

- This table covers all code files in the foundation commit.
- `core/` has no third-party code and no platform or GPU dependency.

## Unknown

- Windows-specific compile behaviour of `core/` has not been observed.
- The CI workflow has not completed a run yet.
- There is no Android, Quest, runtime, builder or game-profile code to map yet.
