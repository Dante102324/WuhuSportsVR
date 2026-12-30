# Architecture

## What exists now

The foundation library exists: a dependency-free C++20 static library, `wuhu_core`, under `core/`, plus the Python repo tools. A Windows setup builder skeleton exists under `setup/` (C#/.NET 8, Avalonia 11.3.24): pinned tool downloads with size and SHA-256 checks into the gitignored `.tools/setup/`, keystore path validation and `local/android/keystore.properties` output. It does not build or sign an APK yet, and its window has not been opened.

An OpenXR hello VR target exists under `app/` (C++20, CMake): a shared frame loop with a Windows x64 D3D11 backend and an Android arm64 Vulkan backend, plus an Android `NativeActivity` shell and an APK build script. OpenXR-SDK is fetched at its pinned commit during the build. The Windows target ran 120 frames under Meta XR Simulator 210.0 (1680x1760 per eye, D3D11, Touch grip poses valid). The Android APK builds and is signed with a disposable debug keystore, but it has not been installed or run on a Quest.

### Input pipeline (implemented, unverified on hardware)

1. A source produces a canonical `wuhu::input::WiiInputFrame`: buttons, accelerometer, gyro, pointer, extension state, Nunchuk stick/accelerometer and flags.
2. Sources are either:
   - **Quest Touch** via `MapQuestControllers`: right hand as Wiimote, or right as Wiimote and left as Nunchuk, with optional left-handed swap. The caller supplies controller samples already expressed in Wii body axes; this layer only maps buttons, clamps/scales motion, maps the pointer and sets the Nunchuk extension fields.
   - **Real Wii Remote** via `ParseWiimoteReport`: parses core buttons and the accelerator high bytes from report IDs `0x30`-`0x37`. Extension and MotionPlus payloads are not decoded yet.
3. The frame serializes to a fixed 48-byte wire form (`core/include/wuhu/input/wiimote_state.h`, format in `formats.md`) with a 32-bit FNV-1a checksum for future lockstep packets.

Wiimote helpers also build LED/rumble and data-reporting output reports, and compute the legacy pairing PIN bytes from the host or remote Bluetooth address (WiiBrew reference in `THIRD-PARTY.md`).

### Comfort (implemented, not wired to a headset)

`wuhu::vr::SnapTurn` latches a stick push past a threshold and emits one turn step; it rearms only after the stick falls below a release threshold.

### Online codec (implemented, no transport)

`wuhu::net::EncodeRoomCode` and `DecodeRoomCode` map a 30-bit value to and from six uppercase characters using a fixed 32-symbol alphabet that omits confusable characters. No lobby, transport or lockstep logic exists yet.

## Planned parts (not in the repo yet)

- **OpenXR targets**: the hello VR loop in `app/` is the base: a Windows x64 target (currently D3D11) for Meta XR Simulator and an Android arm64 Quest target (Vulkan) that is currently a `NativeActivity` shell with no Java/Kotlin code. Still planned: one full rendering and input layer wired to the game runtime (including whether the Windows target moves to Vulkan), a Kotlin launcher, and one native game library per profile in a fresh process. The PC target is for functional checks with simulated head and Touch input; it does not reproduce Quest performance, foveation, thermals, Android Bluetooth or the Quest OS.
- **Generic runtime**: pinned Wiicompiled translator/runtime plus aurora/Dawn, adapted for Quest. No game-specific hooks yet.
- **Game profiles**: our own `SP2E01` extracted-folder validation and analysis, function maps, scene/object hooks and first-person camera rigs. `docs/roadmap.md` orders this work. `P1.1` records both executables' hashes, entry point `0x80006310`, section tables, address-based function maps and static scene/object reference lists; hooks and runtime scene/object logging are still to be built.
- **VR and resolution**: OpenXR at 1832x1920 per eye, 72 Hz default, multiview stereo, dynamic internal scale with EASU/RCAS upscaling, foveation, frame interpolation and high-resolution panels.
- **Free roam**: native C++ Wuhu Island mode with setup-time asset cooking, Jolt Physics, own Mii renderer, venue markers that launch recompiled sports.
- **Online**: our own protocol (libdatachannel/libjuice), Go room service, 60 Hz input lockstep for sports, host-authoritative shared free roam first, headless room servers later.
- **Setup builder**: Windows x64 C#/.NET 8 Avalonia app producing one self-contained signed APK. Skeleton in `setup/`; the APK build, tool downloads beyond the pinned list and signing are still to be added.

## Constraints that shape the design

- Only `SP2E01` is supported first; no PAL or standalone disc addresses are assumed.
- No PC during play. Setup builds everything; the headset runs offline.
- 72 Hz is the guaranteed target; 90 Hz is optional.
- Clean-room rules apply to all game-specific work; see `clean-room.md`.

## Known

- The implemented code has no dependency on a GPU, OpenXR, Android or a Wii disc.
- Pointer coordinates are canonical (0-1023 left-to-right, 0-767 top-to-bottom), not raw IR sensor values.
- Quest motion scaling constants are initial approximations, not calibrated against Wii hardware.
- The `SP2E01` game executables are Wii Sports `US/sys/sports/SportsPackUP.dol` and Wii Sports Resort `US/sys/resort/WiiSports2P.dol` under `DATA/files`; both have entry point `0x80006310` and the same `.init` layout (`P1.1` report). Meta XR Simulator 210.0 is installed on the owner's PC (extracted with `msiexec /a`, not system-installed) and presents `Meta Quest 3` (vendor 10291). The Windows hello VR target ran 120 frames under it with D3D11 (`XR_KHR_D3D11_enable`), two 1680x1760 eye swapchains, valid head and Touch grip poses, and exit code 0. Meta's own notes say the simulator is for functional testing, not hardware performance parity.

## Unknown

- Real Quest controller axis conventions and the required transform into Wii body axes: to be measured in the Quest shell task; simulated controller values in Meta XR Simulator still need checking.
- Real Wiimote HID access on Horizon OS; spike pending.
- Actual frame-rate cost of the planned VR renderer and free-roam scene; no measurements exist. The simulator cannot answer Quest performance questions.
- Whether the Quest shell APK starts on a Quest 3S (manifest categories, `xrInitializeLoaderKHR`, Vulkan path); it is only built and signed, not installed or run.
- Whether the Windows target should stay on D3D11 or move to Vulkan when the full renderer is added; not decided.
- Whether the Touch trigger float reads correctly in the simulator; only the default grip poses (trigger 0.00) were observed, and the simulator's stereo image was not viewed.
- Semantic names of functions and runtime scene/object load behaviour in the two game executables; `P1.1` gives address-based maps and static reference lists only.
- Whether the setup builder Avalonia window opens and works on the owner's desktop; only build, core tests and `--verify-tools` were run (`P0.6`).
- Which setup tools the builder must download for a full APK build (Wiicompiled translator inputs, LLVM, Android SDK/NDK) and their pinned SHA-256; not chosen yet.
