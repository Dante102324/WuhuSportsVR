# Clean-room rules

The owner wants Wuhu Sports VR built from the ground up, not copied from other people's game-specific recomp projects. These rules bind every agent.

## Allowed

- General Wii decompilation/recompilation infrastructure and generic libraries: Wiicompiled's translator and generic Wii runtime, aurora, Dawn, SDL3, OpenXR, Jolt Physics, meshoptimizer, libdatachannel/libjuice and similar. Record each in `THIRD-PARTY.md` with its licence, pin and role.
- General Wii tooling for analysis, extraction and builds: DolphinTool, dtk, compilers, SDKs. Verify licences before linking or vendoring.
- Public hardware and protocol documentation, including WiiBrew's Wiimote page. Facts learned from documentation are fine; copied code is not.
- The owner's own extracted disc folder and console data at setup time. Nothing from them is committed except facts such as hashes.

## Not allowed as a source

- No code, address maps, hook lists, function offsets, configs, scripts or assets from game-specific recomp projects for these games or their relatives, including ViiSportsResort, sports-collection-nx, SportsRecomp, ResortRecomp, ResortCompiled and similar.
- Those projects may be read as prior art for general ideas, but every implementation here must be written for this repo. If a specific fact came from reading one of them rather than from our own analysis, log the source in the task report.
- No game code, ROMs, extracted disc files, cooked Nintendo assets, textures, fonts or Mii dumps are committed.

## Provenance we keep

- `THIRD-PARTY.md`: external code, tools, licences, pins.
- `docs/code-map.md`: what each original file does.
- `reports/`: how game-specific facts (hashes, addresses, scene IDs, hook behaviour) were obtained.
- Every game-specific symbol or offset must trace to our own binary analysis, generated code, runtime log or device test. If it is not verified, mark it `Unknown`.

## Known

- `core/` is original code. The Wiimote report bit layout, report IDs, LED/rumble report bytes and pairing PIN reversal follow WiiBrew's public "Wiimote" page.
- No third-party source code is currently vendored. Pins and confirmed licences are in `THIRD-PARTY.md` (`P0.5`). The setup builder (`setup/`, `P0.6`) links Avalonia 11.3.24 (MIT) and test packages from NuGet; its pinned `dtk` download is verified by SHA-256 into a gitignored cache. The hello VR target (`app/`, `P0.7`) fetches OpenXR-SDK (Apache-2.0) at its pinned commit during the build and links it; the source stays in the build tree. `P1.1` analyses the two game DOLs with our own `tools/analyze_exec.py` and the pinned dtk tool; function labels are dtk's automatic `fn_<address>` names, no maps or names come from other game projects, and game-derived maps and lists stay in the gitignored `local/` folder.

## Unknown

- Whether the Wiicompiled runtime needs patches for our Quest/OpenXR layer; the hello VR target (`P0.7`) uses only OpenXR-SDK, so the Wii runtime was not built yet. Check in `P1.2`.
- Whether the pinned aurora fork builds against the pinned Dawn commit; not built yet. Check when the runtime is first built (`P1.2`).
