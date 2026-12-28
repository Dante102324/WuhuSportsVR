# Third-party components

This file tracks code and tools that are not original to Wuhu Sports VR. The project's own code is GPL-3.0 (see `LICENSE`).

## Vendored or linked code

None yet. General infrastructure is allowed by the clean-room rules, but nothing has been vendored into this repository.

| Component | Role | Licence (verify before vendoring) | Pin | Status |
| --- | --- | --- | --- | --- |
| Wiicompiled translator and generic runtime | PowerPC-to-C++ translation and generic Wii HLE | GPL-3.0 | none | planned |
| aurora | GX compatibility layer | MIT | none | planned |
| Dawn | WebGPU/Vulkan implementation used by aurora | BSD-3-Clause | none | planned |
| SDL3 | Window, input and platform layer | zlib | none | planned |
| OpenXR loader | OpenXR API loader | Apache-2.0 | none | planned |
| Jolt Physics | Free-roam collision and vehicles | MIT | none | planned |
| meshoptimizer | LODs and mesh processing | MIT | none | planned |
| libdatachannel / libjuice | Online transport (ICE, DTLS, data channels) | MPL-2.0 (verify) | none | planned |

Exact licences marked "verify" must be checked against the pinned source before the component is added or linked.

## Build and analysis tools

These are planned as setup-time tools and are not bundled unless stated:

- DolphinTool (Dolphin Emulator project) for disc extraction; GPL-2.0-or-later (verify).
- dtk (decomp-toolkit) for binary analysis; licence to verify before use.
- .NET 8 SDK for the Wiicompiled translator and planned setup builder.
- Android SDK/NDK and JDK for building the Quest app.
- CMake, Ninja or Make, and a C++20 compiler.

## Documentation references

- WiiBrew, "Wiimote" (https://wiibrew.org/wiki/Wiimote): public protocol reference for core buttons, accelerometer reporting, report IDs, LED/rumble reports and Bluetooth pairing PIN rules. No code copied.
- GNU GPL-3.0 text in `LICENSE` from https://www.gnu.org/licenses/gpl-3.0.txt.

## Assets and game data

No game assets are included. `SP2E01`, Mii data and any system fonts come from the user's own disc and console. Wii Sports, Wii Sports Resort, Wuhu Island and Nintendo are trademarks of Nintendo; this project is unofficial and not endorsed by Nintendo.
