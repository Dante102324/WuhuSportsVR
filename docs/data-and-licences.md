# Data and licences

## Inputs supplied by the owner

| Input | Used for | Status | Committed? |
| --- | --- | --- | --- |
| `SP2E01` US combo disc image (`Wii Sports` + `Wii Sports Resort`) | Translation, game data, free-roam assets | placeholder `<SP2E01_IMAGE>`; not yet seen by the tools; expected raw ISO for `validate_disc.py` | no (`.gitignore` covers disc images) |
| vWii FaceLib / Mii export | Mii parts and Mii database for the games and free-roam avatars | placeholder `<VWII_FACELIB_DIR>`; not consumed yet | no (`.gitignore` covers `RFL_*.dat`, `FFLResHigh.dat`, `*.mii`) |
| System fonts | Original game text and fallback | planned: imported or free replacement IPL fonts | no (`.gitignore` covers font files) |
| APK signing keystore | Reinstallable personal APK | placeholder `<KEYSTORE_PATH>`; builder not written | no (`.gitignore` covers keystores and keys) |

No game data is in git. Every user builds from their own disc and should not share the APK, translated code or cooked assets.

## Licence

- Project code: GPL-3.0; full text in `LICENSE` (downloaded from gnu.org).
- Planned general dependencies are listed with status and licence notes in `THIRD-PARTY.md`. None are vendored yet.
- No third-party code has been copied into `core/` or `tools/`.
- WiiBrew's "Wiimote" page is the public reference for the HID report layout and pairing rules implemented in `core/`. No code was copied.

## Known

- The validator checks only the raw header fields listed in `tools.md`; it does not prove the dump is complete or undamaged.
- SHA-256 of the owner's image is not recorded yet.

## Unknown

- Exact disc revision/build on the owner's `SP2E01` image and the hashes of its game executables.
- Where the vWii FaceLib files will be exported from and their filenames.
- Confirmation of every planned dependency licence before pinning; see `THIRD-PARTY.md`.
