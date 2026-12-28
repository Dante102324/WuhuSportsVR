# Tools and commands

Setup and test commands are in [README.md](../README.md#quick-start-no-rom-needed). This page describes what each tool does and its limits.

## `tools/validate_disc.py`

Raw ISO header validator and hasher for the owner's combo disc.

```text
python tools/validate_disc.py <image> [--json] [--skip-hash]
```

- Checks the first `0x20` bytes: game ID at `0x00`-`0x05`, disc number at `0x06`, revision at `0x07`, Wii magic `5d 1c 9e a3` at `0x18`-`0x1b`.
- Accepted only when game ID is exactly `SP2E01` and the magic matches.
- Prints size and SHA-256 of the whole file unless `--skip-hash` is given.
- Exit code `0` = accepted, `2` = read but rejected, `1` = input error.
- Does not extract files, find game executables, or read RVZ/WBFS/GCZ containers. A compressed image will fail the raw ISO magic check.

## `tools/check_repo.py`

```text
python tools/check_repo.py
```

Checks that required root/docs files exist, factual docs contain `## Known` and `## Unknown`, `docs/state.md` has its required sections, the roadmap has its closing task-panel line, and no ROM/artefact/secret-like files are sitting in the working tree. It does not replace code tests.

## Python tool tests

`tools/tests/` contains `unittest` cases for the two tools. They use synthetic data and need no ROM. CI runs them from the repository root.

## Core tests

`core/` builds `wuhu_core_tests`; CTest runs the same binary. Tests cover input frame wire round-trip and validation, report parsing and output helpers, pairing PIN reversal, Quest mapping modes, snap turn latching and room codes.

## Known

- Tool flags and exit codes above match the code in `tools/`.
- `validate_disc.py` uses only the Python standard library.

## Unknown

- No tool has been run against a real `SP2E01` image yet.
- Setup builder, Android build scripts and device commands do not exist yet.
