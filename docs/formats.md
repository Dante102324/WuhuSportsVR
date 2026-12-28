# Formats

Only formats implemented in `core/` are listed. Planned file formats will be added when code exists.

## Canonical Wii input frame (48 bytes)

Defined in `core/include/wuhu/input/wiimote_state.h`; implementation in `core/src/input/wiimote_state.cpp`. All multi-byte fields are little-endian.

| Offset | Size | Field | Range / meaning |
| --- | --- | --- | --- |
| 0 | 4 | `sequence` | uint32 frame counter |
| 4 | 8 | `timestamp_us` | uint64 microseconds from the source clock |
| 12 | 2 | `buttons` | canonical bitmask (below) |
| 14 | 2 | `extension_buttons` | Nunchuk: bit 0 = C, bit 1 = Z |
| 16 | 6 | `accel[3]` | three int16; canonical 0-1023, rest at 512 |
| 22 | 6 | `gyro[3]` | three int16; zero at rest |
| 28 | 1 | `pointer_valid` | 0 or 1 |
| 29 | 1 | `flags` | bit 0 = recenter request; other bits reserved |
| 30 | 2 | `pointer_x` | uint16, 0-1023, left to right |
| 32 | 2 | `pointer_y` | uint16, 0-767, top to bottom |
| 34 | 1 | `nunchuk_present` | 0 or 1 |
| 35 | 1 | `nunchuk_stick_x` | 0-255, 128 centre, +1 is right |
| 36 | 1 | `nunchuk_stick_y` | 0-255, 128 centre, +1 is up |
| 37 | 1 | `motion_plus_present` | 0 or 1 |
| 38 | 6 | `nunchuk_accel[3]` | three uint16, canonical 0-1023, rest at 512 |
| 44 | 4 | checksum | FNV-1a 32-bit over bytes 0-43 |

Canonical button bits in `buttons`: A=0, B=1, 1=2, 2=3, Plus=4, Minus=5, Home=6, Up=7, Down=8, Left=9, Right=10. Extension button bits are separate.

`DeserializeInputFrame` rejects a bad checksum, non-zero/one boolean fields, out-of-range accelerometer values, pointer outside its bounds, reserved flag bits, or an unknown extension button bit. Serialization does not validate; callers must pass a frame satisfying the same rules.

### Quest Touch mapping constants

- Accelerometer: `round(512 + proper_accel_g * 160)`, clamped to 0-1023. 160 counts per g is an initial approximation.
- Gyro: `round(angular_velocity_rad_s * 440)`, clamped to int16. 440 counts per rad/s is an initial approximation.
- Pointer: right/up positive input `(u, v)` in -1..1 maps to `u` -> 0-1023 and `v` -> 0-767; `v = +1` is the top.
- Nunchuk trigger maps to Z, grip or stick click maps to C; right trigger also asserts B.
- The caller must provide accelerometer, gyro and pointer vectors in Wii Remote body axes. The coordinate transform is not implemented here.

## Wiimote HID input reports

`ParseWiimoteReport` expects the report ID at `data[0]`, followed by the payload as sent on the HID interrupt channel.

| Report IDs | Parsed now | Not parsed yet |
| --- | --- | --- |
| `0x30`, `0x31`, `0x32`, `0x33`, `0x34`, `0x35`, `0x36`, `0x37` | core buttons; accelerator high bytes for `0x31`, `0x33`, `0x35`, `0x37` | extension bytes, IR bytes, accelerator low bits |

- Core button bits follow WiiBrew: byte 0 bit 0 Left, 1 Right, 2 Down, 3 Up, 4 Plus; byte 1 bit 0 Two, 1 One, 2 B, 3 A, 4 Minus, 7 Home.
- Accelerometer values are the high byte shifted left by 2, giving 0-1020 with rest near 512; low bits are ignored for now.
- LED/rumble output report: `[0x11, (led_bits & 0x0F) << 4 | (rumble ? 1 : 0)]`.
- Data reporting output report: `[0x12, continuous ? 0x04 : 0x00, mode]`.
- Pairing PIN: the six bytes of the selected Bluetooth address in reverse order. Sync-button bonding uses the host address; temporary 1+2 pairing uses the remote address.

## Room codes

Defined in `core/include/wuhu/net/codec.h`. Six characters from `ABCDEFGHJKLMNPQRSTUVWXYZ23456789` (32 symbols, no `0`, `O`, `1` or `I`). Characters carry 5 bits each, least significant first, encoding 30 bits of a uint32. Decoding is uppercase-only and rejects wrong lengths or symbols outside the alphabet.

## Known

- All formats above are covered by unit tests under `core/tests/core_tests.cpp`.
- Protocol version constant is `1`; no packet envelope exists yet.

## Unknown

- Real device units for Quest accelerometer/gyro and how they must be rotated into Wii body axes.
- Extension encryption/identification, Nunchuk and MotionPlus report decoding.
- Online packet envelope, match snapshot and free-roam asset formats are not designed in code yet.
