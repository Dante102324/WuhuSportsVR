# Third-party components

This file tracks code and tools that are not original to Wuhu Sports VR. The project's own code is GPL-3.0 (see `LICENSE`).

Pins were recorded in task `P0.5` on 2026-12-29 from the GitHub REST API (default branch head commit on that date, licence read from the repository licence file). Source and dates: [reports/20261229-p0.5-infrastructure-pins.md](reports/20261229-p0.5-infrastructure-pins.md).

## Vendored or linked code

No third-party source code is vendored. "Planned" means recorded as a source and pin only; "used" means linked or built during the task named in Status. General infrastructure is allowed by the clean-room rules.

| Component | Repository | Role | Licence (confirmed) | Pin | Status |
| --- | --- | --- | --- | --- | --- |
| Wiicompiled translator and generic runtime | `patchzyy/Wiicompiled` | PowerPC-to-C++ translation and generic Wii HLE (translator and runtime only; no game project files) | GPL-3.0 | `09784341e119436a501bdd08ddb35d6f2c1e825e` (2026-12-29) | planned |
| aurora | `patchzyy/aurora-wiicompiled` (Wiicompiled's `aurora-main` submodule, fork of `encounter/aurora`) | GX compatibility layer used by Wiicompiled | MIT | `d07b6c45a512601c0aab5712a08e4abbff10d8fb` (2026-12-29) | planned |
| aurora (upstream reference) | `encounter/aurora` | Upstream of the fork | MIT | `f77492f74b0a81895511220bafa6bdc7e8bb9734` (2026-11-05) | reference |
| Dawn | `google/dawn` | WebGPU/Vulkan implementation used by aurora | BSD-3-Clause | `e27bc90592786ed47deb01b997824b86bfdf9c78` (2026-12-29) | planned |
| SDL3 | `libsdl-org/SDL` | Window, input and platform layer | zlib | `a7cbb592391756d3e698b8600ba61ff068d489a0` (2026-12-29, `main`) | planned |
| OpenXR loader | `KhronosGroup/OpenXR-SDK` | OpenXR API loader and headers | Apache-2.0 | `955db1688a7e783c24a3a6bf48f9ebef203715b9` (OpenXR SDK 1.1.67, 2026-12-28) | used in `P0.7` (fetched during the build at the pin; not vendored) |
| Jolt Physics | `jrouwe/JoltPhysics` | Free-roam collision and vehicles | MIT | `89f6709ac5f0b6fdcde58a0adab966ca74ed3fda` (2026-12-29) | planned |
| meshoptimizer | `zeux/meshoptimizer` | LODs and mesh processing | MIT | `f2b5da2c1fbc763a63f273c0f26fcf7e99e974ce` (2026-12-29) | planned |
| libdatachannel | `paullouisageneau/libdatachannel` | Online transport (ICE, DTLS, data channels) | MPL-2.0 | `93d430e7a84e552de55c8d39a3a4ce74e11b017c` (2026-12-29) | planned |
| libjuice | `paullouisageneau/libjuice` | ICE transport used by libdatachannel | MPL-2.0 | `9e07c2bfbcb09229240f784f9f84c47e2526f6ff` (2026-12-25) | planned |
| Avalonia | `AvaloniaUI/Avalonia` (NuGet 11.3.24) | Window shell for the Windows setup builder | MIT | NuGet package 11.3.24 (used by `setup/`); no git pin | linked in `setup/src/Setup.App` (P0.6) |

Notes:

- The setup builder (`P0.6`) references Avalonia 11.3.24, Avalonia.Desktop 11.3.24 and Avalonia.Themes.Fluent 11.3.24 (MIT) from NuGet, and test-only packages xUnit 2.9.3, xunit.runner.visualstudio 2.8.2 and Microsoft.NET.Test.Sdk 17.11.1.
- `P0.7`: `app/CMakeLists.txt` fetches OpenXR-SDK at the pinned commit with CMake FetchContent into the build tree; `-DFETCHCONTENT_SOURCE_DIR_OPENXR_SDK=<path>` reuses a local checkout. The Windows target statically links the OpenXR loader; the Android target packages `libopenxr_loader.so`. The MinGW build adds `WINAPI_PARTITION_SYSTEM=1` because MinGW's `winapifamily.h` lacks it and the loader builds with `-Werror=undef`. No OpenXR-SDK source is in git.
- Wiicompiled's own `THIRD-PARTY-NOTICES.md` lists transitive components it uses: Dolphin data files and Riivolution port (GPL-2.0-or-later), pugixml (MIT), Crypto++ 8.9.0 (Boost Software License 1.0), toml11 4.4.0 (MIT), YamlDotNet (MIT), libco (ISC), Mbed TLS 3.6.7 (Apache-2.0 or GPL-2.0-or-later), DirectXShaderCompiler (NCSA), libusb (LGPL-2.1-or-later, linked into SDL on Windows), Abseil (Apache-2.0), Dear ImGui (MIT), {fmt} (MIT), xxHash (BSD-2-Clause), zlib (zlib), libpng (PNG Reference Library License v2), FreeType 2.14.3 (FreeType License), Zstandard 1.5.7 (BSD-3-Clause), SQLite (public domain), Tracy (BSD-3-Clause), C++/WinRT (MIT), nodtool (MIT or Apache-2.0), magic_enum (MIT, in aurora), libogc-derived SRAM structures (zlib-style, in aurora). Which of these are needed on Android is `Unknown`; confirm when linking.
- Wiicompiled builds with a fetched prebuilt Dawn `v20260603.191052` and SDL 3.4.4. Whether the pinned Dawn and SDL commits work with the pinned aurora fork is `Unknown`; check in `P0.7`.
- MPL-2.0 (libdatachannel, libjuice) is compatible with GPL-3.0 through its secondary-licence clause; the MPL files stay under MPL-2.0.

## Build and analysis tools

These are setup-time tools and are not bundled unless stated:

| Tool | Repository | Licence (confirmed) | Pin | Status |
| --- | --- | --- | --- | --- |
| DolphinTool (Dolphin Emulator project), disc extraction | `dolphin-emu/dolphin` | GPL-2.0-or-later (`COPYING`) | `eb282819b2cf1a1fe8dcfa58a36354a777b3c0d0` (2026-12-29) | planned |
| dtk (decomp-toolkit), binary analysis | `encounter/decomp-toolkit` | Apache-2.0 and MIT (`LICENSE-APACHE`, `LICENSE-MIT`) | `3eb731496df4166bd26a0fe7979645f9262757ba` (version 1.9.1, 2026-11-15) | planned |
| NUSDownloader (WiiDatabase mod), optional system-title fallback; not yet used | `WiiDatabase/nusdownloader` | GPL-3.0 (`LICENSE`) | `8a12a538cef7c9d4fb2f0d9bf8c43522877a056a` (2022-03-23) | planned; downloaded system content is the owner's responsibility and stays out of git |

Other platform tools, not pinned as sources:

- Meta XR Simulator (Meta) for no-headset OpenXR functional testing on Windows; proprietary Meta tool, not redistributed. Version 210.0 was downloaded on 2026-12-30 from Meta's Windows download page (MSI SHA-256 `e6626fcbc3ef18ad9aa25555a4a73d95339f8f7879fe5982a3c7a6bdded01024`) and extracted with `msiexec /a` on the owner's PC. Its bundled Windows App Runtime 1.5 `Main` and `DDLM` MSIX packages were added for the current user; without them the frontend fails to start.
- .NET 8 SDK for the Wiicompiled translator and setup builder.
- Android command-line tools 24.0 (build 17093898), `platforms/android-36`, `build-tools/36.0.0`, NDK `30.0.16248370` and the JDK already on the owner's PC (27.0.1.1) build the Quest shell APK. These are local tools, not redistributed and not yet pinned in `setup/pins/tools.json`. No Gradle or Android Studio is used.
- CMake, Ninja or Make, and a C++20 compiler.

## Documentation references

- WiiBrew, "Wiimote" (https://wiibrew.org/wiki/Wiimote): public protocol reference for core buttons, accelerometer reporting, report IDs, LED/rumble reports and Bluetooth pairing PIN rules. No code copied.
- GNU GPL-3.0 text in `LICENSE` from https://www.gnu.org/licenses/gpl-3.0.txt.

## Assets and game data

No game assets are included. `SP2E01`, Mii data and any system fonts come from the user's own disc and console. Wii Sports, Wii Sports Resort, Wuhu Island and Nintendo are trademarks of Nintendo; this project is unofficial and not endorsed by Nintendo.
