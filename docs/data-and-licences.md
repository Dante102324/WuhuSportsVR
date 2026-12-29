# Data and licences

## Inputs supplied by the owner

| Input | Used for | Status | Committed? |
| --- | --- | --- | --- |
| `SP2E01` extracted disc folder (`Wii Sports` + `Wii Sports Resort`) | Translation, game data, free-roam assets | validated in `P0.4`: wrapper folder whose `DATA/` child holds `sys/` (all five system files) and `files/`; header `SP2E01`, disc 0, version 0; hashes in `reports/20261229-p0.4-sp2e01-intake.md` | no (`.gitignore` covers `*.wbfs`, `extracted/`, `local/`; keep the folder outside the repo or under `local/`) |
| vWii FaceLib / Mii export | Mii parts and Mii database for the games and free-roam avatars | placeholder `<VWII_FACELIB_DIR>`; not consumed yet. Own Miis need this or an in-app Mii maker; default/temporary Miis should be tried first so the Wii U is not a blocker for early PC work | no (`.gitignore` covers `RFL_*.dat`, `FFLResHigh.dat`, `*.mii`) |
| System fonts | Original game text and fallback | planned: imported or free replacement IPL fonts | no (`.gitignore` covers font files) |
| APK signing keystore | Reinstallable personal APK | placeholder `<KEYSTORE_PATH>`; builder skeleton (`P0.6`) validates a `.jks`/`.keystore` path outside the repo and writes `local/android/keystore.properties`; no APK signing yet | no (`.gitignore` covers keystores and keys) |

No game data is in git. Every user builds from their own disc and should not share the APK, translated code or cooked assets.

## Licence

- Project code: GPL-3.0; full text in `LICENSE` (downloaded from gnu.org).
- Planned general dependencies are listed with status and licence notes in `THIRD-PARTY.md`. None are vendored yet.
- No third-party code has been copied into `core/` or `tools/`. The setup builder (`setup/`) references Avalonia 11.3.24 and test packages from NuGet; licence notes are in `THIRD-PARTY.md`.
- `setup/pins/tools.json` pins one tool download (`dtk` 1.9.1, Windows x64, Apache-2.0 OR MIT) with its release SHA-256; downloaded files go to the gitignored `.tools/setup/`.
- WiiBrew's "Wiimote" page is the public reference for the HID report layout and pairing rules implemented in `core/`. No code was copied.

## Firmware and NUSDownloader (optional, not used yet)

No firmware or console system files are in the repo. The intended order is to take what the disc already provides and use free replacement fonts; firmware downloads are a fallback, not a prerequisite for `P0.4`.

- **Disc Mii resources**: community format notes say Wii games that use Miis can carry `RFL_Res.dat` inside `/contents/RFLRes01.arc`; `RFL_DB.dat` is the console's Mii database (WiiBrew). Whether the owner's extracted `SP2E01` folder carries `RFLRes01.arc` is `Unknown` until its contents are inspected in `P1.1`.
- **Fonts**: the plan uses free replacement IPL fonts (Dolphin's) unless the owner imports their own later.
- **NUSDownloader**: WiiBrew documents it as a Windows tool that downloads, decrypts and packs NUS system titles into WADs. WiiBrew also notes that the v1.9 NUS-Fix mod (2022) switches to the Wii U CDN because NUS was down. Downloading Nintendo system titles through it is a copyright/ToS grey area and grants no game rights; anything downloaded must stay out of git. It has not been run for this project.
- The game's own Face Library resources may make NUSDownloader unnecessary for boot; only `P1.1`/`P1.2` can confirm whether a system file is missing.

## Known

- The validator checks only `sys/boot.bin` header fields and hashes existing files among `sys/boot.bin`, `sys/main.dol`, `sys/fst.bin`, `sys/bi2.bin` and `sys/apploader.img`; it does not read `files/` and cannot prove the dump is complete or undamaged.
- The owner's dump is a `.wbfs` already extracted into a folder. `tools/validate_disc.py` accepted it and hashed its system files; layout and hashes are in `reports/20261229-p0.4-sp2e01-intake.md`. `DATA/files` (about 982 MB on disk) was not read.
- `RFL_DB.dat` holds Mii entries plus a CRC-16; the format is documented on WiiBrew, but no parser exists in this repo yet.

## Unknown

- Whether `DATA/files` is complete or undamaged, and the layout of the two game executables; to check in `P1.1`.
- Whether the extracted `SP2E01` folder contains `RFLRes01.arc` / `RFL_Res.dat`, and whether an empty or generated `RFL_DB.dat` is enough to boot with temporary Miis.
- Where the vWii FaceLib files will be exported from and their filenames.
- Whether NUSDownloader works on the owner's PC today (CDN availability, .NET runtime) and whether any system file beyond free fonts is actually needed.
- Confirmation of every planned dependency licence before pinning; see `THIRD-PARTY.md`.
