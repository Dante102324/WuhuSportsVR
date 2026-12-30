# Data and licences

## Inputs supplied by the owner

| Input | Used for | Status | Committed? |
| --- | --- | --- | --- |
| `SP2E01` extracted disc folder (`Wii Sports` + `Wii Sports Resort`) | Translation, game data, free-roam assets | validated in `P0.4`: wrapper folder whose `DATA/` child holds `sys/` (all five system files) and `files/`; header `SP2E01`, disc 0, version 0; hashes in `reports/20261229-p0.4-sp2e01-intake.md`. `P1.1`: both game DOLs under `DATA/files/US/sys/` hashed, entry points and section tables recorded; scene/object reference lists and address-based function maps made; no `RFLRes01.arc`/`RFL_Res.dat` in `files/` (`reports/20261230-p1.1-sp2e01-executables.md`) | no (`.gitignore` covers `*.wbfs`, `extracted/`, `local/`; keep the folder outside the repo or under `local/`) |
| vWii FaceLib / Mii export | Mii parts and Mii database for the games and free-roam avatars | placeholder `<VWII_FACELIB_DIR>`; not consumed yet. Own Miis need this or an in-app Mii maker; default/temporary Miis should be tried first so the Wii U is not a blocker for early PC work | no (`.gitignore` covers `RFL_*.dat`, `FFLResHigh.dat`, `*.mii`) |
| System fonts | Original game text and fallback | planned: imported or free replacement IPL fonts | no (`.gitignore` covers font files) |
| APK signing keystore | Reinstallable personal APK | placeholder `<KEYSTORE_PATH>`; builder skeleton (`P0.6`) validates a `.jks`/`.keystore` path outside the repo and writes `local/android/keystore.properties`; `app/android/build_apk.py` (`P0.7`) signs the hello VR shell with a disposable debug keystore under `.tools/android/` unless `--keystore` is given | no (`.gitignore` covers keystores, keys and `.tools/`) |

No game data is in git. Every user builds from their own disc and should not share the APK, translated code or cooked assets.

## Licence

- Project code: GPL-3.0; full text in `LICENSE` (downloaded from gnu.org).
- General dependencies are listed with status and licence notes in `THIRD-PARTY.md`. None are vendored. `app/` fetches OpenXR-SDK (Apache-2.0) at its pinned commit during the build and links it.
- No third-party code has been copied into `core/` or `tools/`. The setup builder (`setup/`) references Avalonia 11.3.24 and test packages from NuGet; licence notes are in `THIRD-PARTY.md`.
- Android SDK/NDK, the JDK and Meta XR Simulator are local build/test tools on the PC; they are not committed or redistributed by the repo.
- `setup/pins/tools.json` pins one tool download (`dtk` 1.9.1, Windows x64, Apache-2.0 OR MIT) with its release SHA-256; downloaded files go to the gitignored `.tools/setup/`.
- WiiBrew's "Wiimote" page is the public reference for the HID report layout and pairing rules implemented in `core/`. No code was copied.

## Firmware and NUSDownloader (optional, not used yet)

No firmware or console system files are in the repo. The intended order is to take what the disc already provides and use free replacement fonts; firmware downloads are a fallback, not a prerequisite for `P0.4`.

- **Disc Mii resources**: community format notes say Wii games that use Miis can carry `RFL_Res.dat` inside `/contents/RFLRes01.arc`; `RFL_DB.dat` is the console's Mii database (WiiBrew). `P1.1`: the extracted `files/` tree has no file or folder with `RFL`, `Mii` or `face` in its name (no `RFLRes01.arc`, no `RFL_Res.dat`), and a text scan of `DATA/files` found no uncompressed `RFLRes`/`RFL_Res` match. Both game DOLs contain `/shared2/menu/FaceLib/RFL_Res.dat`, `/shared2/menu/FaceLib/RFL_DB.dat` and `/shared2/FaceLib/RFL_Res.dat`. Whether face resources sit in a compressed disc archive or must come from the vWii FaceLib or a generated `RFL_DB.dat` is `Unknown`.
- **Fonts**: the plan uses free replacement IPL fonts (Dolphin's) unless the owner imports their own later.
- **NUSDownloader**: WiiBrew documents it as a Windows tool that downloads, decrypts and packs NUS system titles into WADs. WiiBrew also notes that the v1.9 NUS-Fix mod (2022) switches to the Wii U CDN because NUS was down. Downloading Nintendo system titles through it is a copyright/ToS grey area and grants no game rights; anything downloaded must stay out of git. It has not been run for this project.
- The game's own Face Library resources may make NUSDownloader unnecessary for boot; only `P1.1`/`P1.2` can confirm whether a system file is missing.

## Known

- The validator checks only `sys/boot.bin` header fields and hashes existing files among `sys/boot.bin`, `sys/main.dol`, `sys/fst.bin`, `sys/bi2.bin` and `sys/apploader.img`; it does not read `files/` and cannot prove the dump is complete or undamaged.
- The owner's dump is a `.wbfs` already extracted into a folder. `tools/validate_disc.py` accepted it and hashed its system files; layout and hashes are in `reports/20261229-p0.4-sp2e01-intake.md`. `DATA/files` (about 982 MB on disk) was not read by the validator; `P1.1` read the two game DOLs under it and listed the folder tree. Game-derived maps and lists stay in the gitignored `local/analysis/`; only hashes, counts and names appear in the report.
- `RFL_DB.dat` holds Mii entries plus a CRC-16; the format is documented on WiiBrew, but no parser exists in this repo yet.
- The debug keystore generated by `app/android/build_apk.py` lives in the gitignored `.tools/android/` folder and is not the owner's keystore.

## Unknown

- Whether `DATA/files` is complete or undamaged (only the two game DOLs and folder names were read in `P1.1`), and the internal layout of its data archives.
- Whether a compressed disc archive, the vWii FaceLib or a generated `RFL_DB.dat` will provide Mii face data and whether an empty or generated `RFL_DB.dat` is enough to boot with temporary Miis.
- Where the vWii FaceLib files will be exported from and their filenames.
- Whether NUSDownloader works on the owner's PC today (CDN availability, .NET runtime) and whether any system file beyond free fonts is actually needed.
- Licence terms of the local Android SDK/NDK, JDK and Meta XR Simulator tools have not been reviewed for redistribution; none are redistributed. These tools are not yet pinned in `setup/pins/tools.json`.
