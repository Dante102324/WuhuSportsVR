# Architecture

## What exists now

The foundation library exists: a dependency-free C++20 static library, `wuhu_core`, under `core/`, plus the Python repo tools. A Windows setup builder skeleton exists under `setup/` (C#/.NET 8, Avalonia 11.3.24): pinned tool downloads with size and SHA-256 checks into the gitignored `.tools/setup/`, keystore path validation and `local/android/keystore.properties` output. It does not build or sign an APK yet, and its window has not been opened.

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

- **OpenXR targets**: one OpenXR/Vulkan rendering and input layer with two platform targets: a Windows x64 development build for Meta XR Simulator and an Android arm64 Quest build. The Quest app adds a Kotlin launcher and loads one native game library per profile in a fresh process. The PC target is for functional checks with simulated head and Touch input; it does not reproduce Quest performance, foveation, thermals, Android Bluetooth or the Quest OS.
- **Generic runtime**: pinned Wiicompiled translator/runtime plus aurora/Dawn, adapted for Quest. No game-specific hooks yet.
- **Game profiles**: our own `SP2E01` extracted-folder validation and analysis, function maps, scene/object hooks and first-person camera rigs. `docs/roadmap.md` orders this work.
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
- Meta's download page describes Meta XR Simulator (Windows version 210.0 when checked) as a lightweight OpenXR runtime for simulating Meta VR devices at the OpenXR API level. Meta's own setup notes say native OpenXR desktop builds can run under it and that it is for functional testing, not hardware performance parity.

## Unknown

- Real Quest controller axis conventions and the required transform into Wii body axes: to be measured in the Quest shell task; simulated controller values in Meta XR Simulator still need checking.
- Real Wiimote HID access on Horizon OS; spike pending.
- Actual frame-rate cost of the planned VR renderer and free-roam scene; no measurements exist. The simulator cannot answer Quest performance questions.
- Whether the Windows OpenXR target starts cleanly under Meta XR Simulator with our chosen Vulkan/Dawn setup; not run yet.
- Whether the setup builder Avalonia window opens and works on the owner's desktop; only build, core tests and `--verify-tools` were run (`P0.6`).
- Which setup tools the builder must download for a full APK build (Wiicompiled translator inputs, LLVM, Android SDK/NDK) and their pinned SHA-256; not chosen yet.
