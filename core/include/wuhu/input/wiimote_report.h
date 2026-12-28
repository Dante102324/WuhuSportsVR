#pragma once

#include "wuhu/input/wiimote_state.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace wuhu::input {

struct CoreReportResult {
    bool ok = false;
    bool has_accel = false;
    bool has_extension = false;
    uint8_t report_id = 0;
};

// Parses one input report as received on the HID interrupt channel. `data[0]`
// is the report ID and the remaining bytes are its payload.
// Currently covers core buttons for reports 0x30-0x37 and accelerator high
// bytes for 0x31, 0x33, 0x35 and 0x37. Extension, IR and low accelerator bits
// are not decoded.
CoreReportResult ParseWiimoteReport(const uint8_t* data, std::size_t size, WiiInputFrame& out);

// Output report 0x11: high nibble selects LEDs, bit 0 controls rumble.
std::array<uint8_t, 2> MakeLedRumbleReport(uint8_t led_bits, bool rumble);

// Output report 0x12: continuous reporting flag and data reporting mode.
std::array<uint8_t, 3> MakeDataReportingReport(bool continuous, uint8_t mode);

// Legacy pairing PIN bytes. With the SYNC button the host Bluetooth address is
// reversed; with 1+2 temporary pairing the remote address is reversed.
std::array<uint8_t, 6> ComputePairingPin(bool sync_button_bonding,
                                         const std::array<uint8_t, 6>& host_address,
                                         const std::array<uint8_t, 6>& remote_address);

}  // namespace wuhu::input
