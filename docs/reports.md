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

- None yet. The foundation commit contains code and tests written without a shell; the first report should record the first real safety-net run and `SP2E01` validation (`P0.4`).
