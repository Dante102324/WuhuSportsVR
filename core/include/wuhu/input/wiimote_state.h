#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace wuhu::input {

// Canonical Wiimote buttons. These bits are internal to Wuhu Sports VR and are
// packed into the wire form below; they are not raw HID bits.
inline constexpr uint16_t kWiiButtonA = 1u << 0;
inline constexpr uint16_t kWiiButtonB = 1u << 1;
inline constexpr uint16_t kWiiButtonOne = 1u << 2;
inline constexpr uint16_t kWiiButtonTwo = 1u << 3;
inline constexpr uint16_t kWiiButtonPlus = 1u << 4;
inline constexpr uint16_t kWiiButtonMinus = 1u << 5;
inline constexpr uint16_t kWiiButtonHome = 1u << 6;
inline constexpr uint16_t kWiiButtonUp = 1u << 7;
inline constexpr uint16_t kWiiButtonDown = 1u << 8;
inline constexpr uint16_t kWiiButtonLeft = 1u << 9;
inline constexpr uint16_t kWiiButtonRight = 1u << 10;
inline constexpr uint16_t kWiiButtonsKnown = (1u << 11) - 1u;

inline constexpr uint16_t kNunchukButtonC = 1u << 0;
inline constexpr uint16_t kNunchukButtonZ = 1u << 1;
inline constexpr uint16_t kNunchukButtonsKnown = kNunchukButtonC | kNunchukButtonZ;

inline constexpr int kWiiAccelMin = 0;
inline constexpr int kWiiAccelMax = 1023;
inline constexpr int kWiiAccelRest = 512;
inline constexpr int kPointerMaxX = 1023;
inline constexpr int kPointerMaxY = 767;

inline constexpr uint8_t kInputFlagRecenter = 1u << 0;
inline constexpr uint8_t kInputFlagsKnown = kInputFlagRecenter;

enum class ControllerMode : uint8_t {
    SingleWiimote = 0,
    WiimoteAndNunchuk = 1,
};

// One canonical controller state for a single simulation tick. Ranges and wire
// layout are documented in docs/formats.md.
struct WiiInputFrame {
    uint32_t sequence = 0;
    uint64_t timestamp_us = 0;
    uint16_t buttons = 0;
    uint16_t extension_buttons = 0;
    std::array<int16_t, 3> accel{kWiiAccelRest, kWiiAccelRest, kWiiAccelRest};
    std::array<int16_t, 3> gyro{0, 0, 0};
    uint8_t pointer_valid = 0;
    uint8_t flags = 0;
    uint16_t pointer_x = 0;
    uint16_t pointer_y = 0;
    uint8_t nunchuk_present = 0;
    uint8_t nunchuk_stick_x = 128;
    uint8_t nunchuk_stick_y = 128;
    uint8_t motion_plus_present = 0;
    std::array<uint16_t, 3> nunchuk_accel{kWiiAccelRest, kWiiAccelRest, kWiiAccelRest};

    bool operator==(const WiiInputFrame&) const = default;
};

inline constexpr std::size_t kWiiInputFrameWireSize = 48;

bool IsValidInputFrame(const WiiInputFrame& frame);
uint32_t InputFrameChecksum(const WiiInputFrame& frame);
std::array<uint8_t, kWiiInputFrameWireSize> SerializeInputFrame(const WiiInputFrame& frame);
bool DeserializeInputFrame(const std::array<uint8_t, kWiiInputFrameWireSize>& bytes,
                           WiiInputFrame& out);

}  // namespace wuhu::input
