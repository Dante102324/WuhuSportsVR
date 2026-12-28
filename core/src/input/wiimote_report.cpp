#include "wuhu/input/wiimote_report.h"

namespace wuhu::input {

CoreReportResult ParseWiimoteReport(const uint8_t* data, std::size_t size, WiiInputFrame& out) {
    CoreReportResult result;
    if (data == nullptr || size == 0) return result;

    result.report_id = data[0];
    if (result.report_id < 0x30 || result.report_id > 0x37) return result;
    if (size < 3) return result;

    result.has_accel = result.report_id == 0x31 || result.report_id == 0x33 ||
                       result.report_id == 0x35 || result.report_id == 0x37;
    result.has_extension = result.report_id >= 0x32 && result.report_id <= 0x37;
    if (result.has_accel && size < 6) return result;

    const uint8_t byte0 = data[1];
    const uint8_t byte1 = data[2];
    uint16_t buttons = 0;
    if (byte0 & 0x01u) buttons |= kWiiButtonLeft;
    if (byte0 & 0x02u) buttons |= kWiiButtonRight;
    if (byte0 & 0x04u) buttons |= kWiiButtonDown;
    if (byte0 & 0x08u) buttons |= kWiiButtonUp;
    if (byte0 & 0x10u) buttons |= kWiiButtonPlus;
    if (byte1 & 0x01u) buttons |= kWiiButtonTwo;
    if (byte1 & 0x02u) buttons |= kWiiButtonOne;
    if (byte1 & 0x04u) buttons |= kWiiButtonB;
    if (byte1 & 0x08u) buttons |= kWiiButtonA;
    if (byte1 & 0x10u) buttons |= kWiiButtonMinus;
    if (byte1 & 0x80u) buttons |= kWiiButtonHome;

    out.buttons = buttons;
    if (result.has_accel) {
        // High eight bits only for now; each is scaled into the canonical
        // 0-1023 range so rest (0x80) lands at 512.
        out.accel = {static_cast<int16_t>(data[3] * 4), static_cast<int16_t>(data[4] * 4),
                     static_cast<int16_t>(data[5] * 4)};
    }

    result.ok = true;
    return result;
}

std::array<uint8_t, 2> MakeLedRumbleReport(uint8_t led_bits, bool rumble) {
    return {0x11, static_cast<uint8_t>(((led_bits & 0x0Fu) << 4) | (rumble ? 0x01u : 0x00u))};
}

std::array<uint8_t, 3> MakeDataReportingReport(bool continuous, uint8_t mode) {
    return {0x12, static_cast<uint8_t>(continuous ? 0x04u : 0x00u), mode};
}

std::array<uint8_t, 6> ComputePairingPin(bool sync_button_bonding,
                                         const std::array<uint8_t, 6>& host_address,
                                         const std::array<uint8_t, 6>& remote_address) {
    const auto& source = sync_button_bonding ? host_address : remote_address;
    std::array<uint8_t, 6> pin{};
    for (std::size_t i = 0; i < 6; ++i) pin[i] = source[5 - i];
    return pin;
}

}  // namespace wuhu::input
