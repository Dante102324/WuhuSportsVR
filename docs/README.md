# Docs index

Docs are part of every change. Any commit that changes code, behaviour, data, tools or the plan updates the matching file here in the same commit. A finished task updates every doc it touched before its closing commit.

State only what you can show. Mark guesses `Guess:` and unknowns `Unknown:` with where you saw them. Keep entries short.

## If you change X, update Y

| Change | Update |
| --- | --- |
| `core/` input frame layout, ranges or serialization | [formats.md](formats.md), [architecture.md](architecture.md), [code-map.md](code-map.md) |
| `core/` Wiimote report parsing, LED/rumble, pairing PIN | [architecture.md](architecture.md), [formats.md](formats.md), [code-map.md](code-map.md) |
| `core/` Quest controller mapping or conventions | [architecture.md](architecture.md), [formats.md](formats.md), [code-map.md](code-map.md) |
| `core/` comfort turning | [architecture.md](architecture.md), [code-map.md](code-map.md) |
| `core/` room code or protocol constants | [formats.md](formats.md), [architecture.md](architecture.md), [code-map.md](code-map.md) |
| `tools/validate_disc.py` or the extracted folder layout it expects | [tools.md](tools.md), [data-and-licences.md](data-and-licences.md), [code-map.md](code-map.md) |
| `tools/check_repo.py`, tool tests, `.github/workflows/ci.yml` | [tools.md](tools.md), [code-map.md](code-map.md); [README.md](../README.md) quick start if commands change |
| `.gitignore` or what stays out of git | [AGENTS.md](../AGENTS.md) rule 5 |
| `THIRD-PARTY.md` or dependency pins | [data-and-licences.md](data-and-licences.md), [clean-room.md](clean-room.md) |
| PC paths or placeholders | [AGENTS.md](../AGENTS.md), [handoff-prompt.md](handoff-prompt.md) |
| Task starts, finishes or order changes | [roadmap.md](roadmap.md), [state.md](state.md), [handoff-prompt.md](handoff-prompt.md) first task |
| Architecture, game profiles, VR, free roam, online or builder decisions | [architecture.md](architecture.md), [state.md](state.md); add a format note if data layouts change |
| Any verification result or report | [reports.md](reports.md), [state.md](state.md) if standing changes; add the report under `reports/` |
| Clean-room boundary or allowed reference | [clean-room.md](clean-room.md), [data-and-licences.md](data-and-licences.md) |
| This doc list or documentation rules | This file, [AGENTS.md](../AGENTS.md) |

## Docs

- [state.md](state.md) - what is done, in progress, open questions and the next step. Read first.
- [roadmap.md](roadmap.md) - tasks in order with status; the PC agents cannot see the app's task panel.
- [architecture.md](architecture.md) - what exists now and the planned system parts.
- [formats.md](formats.md) - concrete data formats and conventions implemented in `core/`.
- [code-map.md](code-map.md) - every module, script and test in the repo, with purpose and status.
- [tools.md](tools.md) - CLIs, flags and tests. Setup commands live in the [README](../README.md).
- [data-and-licences.md](data-and-licences.md) - input data, what is and is not committed, licences.
- [clean-room.md](clean-room.md) - what may be reused and what must be original.
- [reports.md](reports.md) - report loop and what reports have shown so far.
- [handoff-prompt.md](handoff-prompt.md) - paste-ready prompt for a new agent session.

Root entry points: [AGENTS.md](../AGENTS.md), [CLAUDE.md](../CLAUDE.md), [README.md](../README.md), [THIRD-PARTY.md](../THIRD-PARTY.md).

## House rules

- Facts need evidence: a file path, command, test, device log or recorded checksum. If it was not run, say so.
- Do not paste run instructions from the README into other docs; link to the README instead.
- `docs/state.md` and `docs/roadmap.md` must agree with each other and with the latest report.
- Do not commit ROMs, translated game code, cooked Nintendo assets, raw logs, captures, keystores or personal paths the owner has not chosen to record.
