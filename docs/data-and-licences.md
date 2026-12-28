# Data and licences

## Inputs supplied by the owner

| Input | Used for | Status | Committed? |
| --- | --- | --- | --- |
| `SP2E01` US combo disc image (`Wii Sports` + `Wii Sports Resort`) | Translation, game data, free-roam assets | placeholder `<SP2E01_IMAGE>`; not yet seen by the tools; expected raw ISO for `validate_disc.py` | no (`.gitignore` covers disc images) |
| vWii FaceLib / Mii export | Mii parts and Mii database for the games and free-roam avatars | placeholder `<VWII_FACELIB_DIR>`; not consumed yet. Own Miis need this or an in-app Mii maker; default/temporary Miis should be tried first so the Wii U is not a blocker for early PC work | no (`.gitignore` covers `RFL_*.dat`, `FFLResHigh.dat`, `*.mii`) |
| System fonts | Original game text and fallback | planned: imported or free replacement IPL fonts | no (`.gitignore` covers font files) |
| APK signing keystore | Reinstallable personal APK | placeholder `<KEYSTORE_PATH>`; builder not written | no (`.gitignore` covers keystores and keys) |

No game data is in git. Every user builds from their own disc and should not share the APK, translated code or cooked assets.

## Licence

- Project code: GPL-3.0; full text in `LICENSE` (downloaded from gnu.org).
- Planned general dependencies are listed with status and licence notes in `THIRD-PARTY.md`. None are vendored yet.
- No third-party code has been copied into `core/` or `tools/`.
- WiiBrew's "Wiimote" page is the public reference for the HID report layout and pairing rules implemented in `core/`. No code was copied.

## Firmware and NUSDownloader (optional, not used yet)

No firmware or console system files are in the repo. The intended order is to take what the disc already provides and use free replacement fonts; firmware downloads are a fallback, not a prerequisite for `P0.4`.

- **Disc Mii resources**: community format notes say Wii games that use Miis can carry `RFL_Res.dat` inside `/contents/RFLRes01.arc`; `RFL_DB.dat` is the console's Mii database (WiiBrew). Whether `SP2E01` carries `RFLRes01.arc` is `Unknown` until extraction in `P1.1`.
- **Fonts**: the plan uses free replacement IPL fonts (Dolphin's) unless the owner imports their own later.
- **NUSDownloader**: WiiBrew documents it as a Windows tool that downloads, decrypts and packs NUS system titles into WADs. WiiBrew also notes that the v1.9 NUS-Fix mod (2022) switches to the Wii U CDN because NUS was down. Downloading Nintendo system titles through it is a copyright/ToS grey area and grants no game rights; anything downloaded must stay out of git. It has not been run for this project.
- The game's own Face Library resources may make NUSDownloader unnecessary for boot; only `P1.1`/`P1.2` can confirm whether a system file is missing.

## Known

- The validator checks only the raw header fields listed in `tools.md`; it does not prove the dump is complete or undamaged.
- SHA-256 of the owner's image is not recorded yet.
- `RFL_DB.dat` holds Mii entries plus a CRC-16; the format is documented on WiiBrew, but no parser exists in this repo yet.

## Unknown

- Exact disc revision/build on the owner's `SP2E01` image and the hashes of its game executables.
- Whether `SP2E01` contains `RFLRes01.arc` / `RFL_Res.dat`, and whether an empty or generated `RFL_DB.dat` is enough to boot with temporary Miis.
- Where the vWii FaceLib files will be exported from and their filenames.
- Whether NUSDownloader works on the owner's PC today (CDN availability, .NET runtime) and whether any system file beyond free fonts is actually needed.
- Confirmation of every planned dependency licence before pinning; see `THIRD-PARTY.md`.
