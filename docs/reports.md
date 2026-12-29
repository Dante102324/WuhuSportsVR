# Reports

## The loop

1. Before changing anything, run the safety net in the README and keep the result.
2. After the change, run it again. For PC tasks, also run the relevant build, device or data check.
3. Write a short Markdown report at `reports/YYYYMMDD-<task>-<topic>.md` with:
   - task ID and commit or branch;
   - what was actually run (exact commands);
   - what was observed, including failures and skipped checks;
   - hashes or measurements needed to reproduce the result;
   - what remains unknown.
4. Commit the report with the task's docs commit. Raw logs, screenshots, APKs and device dumps stay local or in ignored folders; only text reports are tracked.
5. Update `docs/reports.md` below if the result changes project state, and update `docs/state.md` / `docs/roadmap.md`.

Reports must not contain ROM data, translated game code, cooked Nintendo assets, keystores, secrets or a full local path the owner has not chosen to record.

## What reports have shown so far

- [reports/20261228-p0.3-ci-foundation.md](../reports/20261228-p0.3-ci-foundation.md): GitHub Actions CI run #1 on `909fd32` finished with status Success (18s), covering the Linux core build/CTest, Python tool tests and repo check. No local Windows run and no real `SP2E01` validation yet; those belong to `P0.4`.
- [reports/20261228-p0.4-windows-safety-net.md](../reports/20261228-p0.4-windows-safety-net.md): CI run #4 on `caf1f7a` passed on a GitHub-hosted `windows-latest` runner (MSVC build, CTest, Python tool tests, repo check). `P0.4` stays in progress until `SP2E01` is validated on the owner's image.
- [reports/20261229-p0.4-folder-validator.md](../reports/20261229-p0.4-folder-validator.md): CI run #6 on `480082f` passed after switching `tools/validate_disc.py` from raw ISO files to the owner's extracted folder layout. Still no real folder has been validated.
- [reports/20261229-p0.4-sp2e01-intake.md](../reports/20261229-p0.4-sp2e01-intake.md): on the owner's Windows PC (base `53ab0be`), the full safety net passed locally (Python tool tests 14/14, repo check, core build with MinGW-w64 GCC 16.2.0 and CTest 1/1) and `tools/validate_disc.py` accepted the real extracted `SP2E01` folder (`DATA/sys/boot.bin`, game ID `SP2E01`, disc 0, version 0, all layout items present). System-file SHA-256 recorded. `P0.4` done.
