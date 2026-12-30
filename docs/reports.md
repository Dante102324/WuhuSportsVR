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
- [reports/20261229-p0.4-sp2e01-intake.md](../reports/20261229-p0.4-sp2e01-intake.md): on the owner's Windows PC (base `53ab0be`), the full safety net passed locally (Python tool tests 14/14, repo check, core build with MinGW-w64 GCC 16.2.0 and CTest 1/1) and `tools/validate_disc.py` accepted the real extracted `SP2E01` folder (`DATA/sys/boot.bin`, game ID `SP2E01`, disc 0, version 0, all layout items present). System-file SHA-256 recorded. `P0.4` done. CI run #8 passed on the pushed commit `311d53d`.
- [reports/20261229-p0.6-setup-builder-skeleton.md](../reports/20261229-p0.6-setup-builder-skeleton.md): on the owner's Windows PC (base `2699242`), the safety net passed. Added the `setup/` .NET 8 solution (Avalonia 11.3.24 window shell, pin manifest, SHA-256 download cache, keystore rules, 26 xUnit tests) after installing .NET 8 SDK 8.0.428 with `dotnet-install.ps1`. Build succeeded; 26/26 tests passed; `--verify-tools` downloaded the pinned `dtk` 1.9.1 and matched its SHA-256. Avalonia 12.2.2 failed to build with the .NET 8 toolchain and was replaced by 11.3.24. The window was not opened; no APK or signing yet. CI run #10 on the pushed commit `9c51e0c` passed all jobs (`core`, `tools`, `windows`, `setup`). `P0.6` done.
- [reports/20261230-p0.7-openxr-hello-vr.md](../reports/20261230-p0.7-openxr-hello-vr.md): on the owner's Windows PC (base `ff5ca31`), the safety net passed on the unmodified and changed trees. Added the `app/` OpenXR hello VR target (Windows D3D11, Android Vulkan) and a NativeActivity Quest shell; OpenXR-SDK is fetched at its pinned commit during the build. Installed Android command-line tools 24.0 with `platforms/android-36`, `build-tools/36.0.0`, `ndk/30.0.16248370`, and Meta XR Simulator 210.0 (extracted with `msiexec /a`; bundled Windows App Runtime 1.5 Main/DDLM MSIX added per user). The Windows target built with MinGW and ran 120 frames under Meta XR Simulator 210.0: system `Meta Quest 3`, D3D11 swapchains 1680x1760 per eye, Touch grip poses valid, exit 0. The Quest APK built, was aligned and v3 debug-signed (`com.wuhusportsvr.hello`, minSdk 29, targetSdk 36, arm64-v8a) but was not installed or run on a Quest. A `vr` CI job was added; CI run #12 on the pushed commit (`4931a6b`) passed all five jobs, including `vr`. `P0.7` done.
- [reports/20261229-p0.5-infrastructure-pins.md](../reports/20261229-p0.5-infrastructure-pins.md): on the owner's Windows PC (base `311d53d`), the safety net passed on the unmodified and changed trees. General infrastructure and tools were pinned from the GitHub REST API on 2026-12-29 with confirmed licences: Wiicompiled (`patchzyy/Wiicompiled`, GPL-3.0, `0978434`), its aurora submodule (`patchzyy/aurora-wiicompiled`, MIT, `d07b6c4`; upstream `encounter/aurora`, MIT, `f77492f`), Dawn (BSD-3-Clause), SDL3 (zlib), OpenXR-SDK (Apache-2.0, 1.1.67), Jolt Physics (MIT), meshoptimizer (MIT), libdatachannel and libjuice (MPL-2.0), plus Dolphin (GPL-2.0-or-later), dtk (Apache-2.0/MIT) and NUSDownloader (GPL-3.0). Nothing vendored or built yet. `P0.5` done.
