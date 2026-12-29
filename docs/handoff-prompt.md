# Handoff prompt

Paste the block below into a new agent session (Freebuff, Antigravity, or a new thread in FreeMilk). Fill the four placeholders from `AGENTS.md` first.

```text
You are picking up Wuhu Sports VR, a clean-room standalone Meta Quest 3S recomp of Wii Sports and Wii Sports Resort from the owner's own US combo disc (SP2E01).

Repo on this Windows PC: <PC_REPO_PATH>
Extracted disc folder (SP2E01 WBFS dump unpacked; contains sys/boot.bin): <SP2E01_FOLDER>
vWii FaceLib/Mii export: <VWII_FACELIB_DIR>
APK signing keystore (not needed for the first task): <KEYSTORE_PATH>

Read the repo first, in this order:
1. AGENTS.md
2. CLAUDE.md
3. docs/state.md
4. docs/README.md
Then read docs/roadmap.md, docs/clean-room.md, docs/architecture.md and docs/code-map.md before editing.

Setup and safety net (run from the repo root; README has the same commands):
  python -m unittest discover -s tools/tests -t . -v
  python tools/check_repo.py
  cmake -S core -B build/core -DCMAKE_BUILD_TYPE=Release
  cmake --build build/core
  ctest --test-dir build/core --output-on-failure

Where things stand: only the foundation exists. docs/state.md is authoritative. GitHub CI now passes on both Linux and Windows (run #4), but the safety net has not been run on this PC and no real `SP2E01` folder has been validated. The owner's input is a `.wbfs` dump already extracted into a folder, not an image file. There is no Quest app, runtime, game profile, free roam, online or setup builder yet. The owner has no Quest or Wii U until 4 January, but the first task needs neither. A Windows OpenXR build can later run under Meta XR Simulator on this PC for functional VR tests without the headset; performance, Android Bluetooth and final checks still need the Quest.

Your exact first task is P0.4 in docs/roadmap.md (currently in progress: the Windows CI safety-net job exists; disc intake is still open):
1. git pull --ff-only.
2. Run the safety net above on the unmodified tree. Record exact commands and results. If a dependency is missing, install it on this PC and say what you installed.
3. Run: python tools/validate_disc.py "<SP2E01_FOLDER>" --json
   If the folder is rejected, missing sys/boot.bin, or its layout is not what the validator expects, report the actual output and do not edit the validator to force a pass.
4. Write reports/YYYYMMDD-p0.4-sp2e01-intake.md with: git commit, commands run, test results, validator JSON, SHA-256, anything that failed or was skipped, and what is still unknown. Do not include ROM data or full private paths.
5. Confirm the placeholders above in AGENTS.md and docs/handoff-prompt.md if the owner gives the real paths; never commit the disc, vWii files, keystores or local paths the owner has not chosen to record.
6. Update docs/state.md, docs/roadmap.md (mark P0.4 done) and docs/reports.md.
7. Commit the report, doc updates and any fixes in one commit with a short imperative message. Do not start P0.5 until this is committed.

How to commit generated reports: text Markdown only under reports/, named YYYYMMDD-<task>-<topic>.md, committed with the task's docs update. Raw logs, captures, APKs, ROMs and dumps stay out of git.

Non-optional rules:
- Pull before touching anything.
- Prove the unmodified case with the safety net before changing anything, and run it again after.
- Docs are part of every change and every finished task: update the matching doc in docs/ in the same commit. A finished task is not done until docs/state.md and docs/roadmap.md say so.
- Work in docs/roadmap.md order; do not build ahead.
- Never invent facts; mark unknowns as Unknown and say where you saw them.
- No code, maps, hooks or configs copied from ViiSportsResort, sports-collection-nx, SportsRecomp, ResortRecomp or similar game-specific recomp projects. General Wii infrastructure is allowed (docs/clean-room.md).
- No ROMs, translated game code, cooked assets, build artefacts, secrets or raw logs in git.
- Say exactly what you actually ran and what you could not run. A finished task is recorded in docs/roadmap.md; the owner ticks it in the app separately.
```
