#include "wuhu/input/wiimote_state.h"

#include <limits>

namespace wuhu::input {
namespace {

void PutU16(uint8_t* p, uint16_t value) {
    p[0] = static_cast<uint8_t>(value & 0xFFu);
    p[1] = static_cast<uint8_t>((value >> 8) & 0xFFu);
}

void PutU32(uint8_t* p, uint32_t value) {
    p[0] = static_cast<uint8_t>(value & 0xFFu);
    p[1] = static_cast<uint8_t>((value >> 8) & 0xFFu);
    p[2] = static_cast<uint8_t>((value >> 16) & 0xFFu);
    p[3] = static_cast<uint8_t>((value >> 24) & 0xFFu);
}

void PutU64(uint8_t* p, uint64_t value) {
    for (int i = 0; i < 8; ++i) {
        p[i] = static_cast<uint8_t>((value >> (8 * i)) & 0xFFu);
    }
}

uint16_t GetU16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8));
}

uint32_t GetU32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}

uint64_t GetU64(const uint8_t* p) {
    uint64_t value = 0;
    for (int i = 0; i < 8; ++i) {
        value |= static_cast<uint64_t>(p[i]) << (8 * i);
    }
    return value;
}

uint32_t Fnv1a(const uint8_t* data, std::size_t size) {
    uint32_t hash = 2166136261u;
    for (std::size_t i = 0; i < size; ++i) {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash;
}

bool IsAccel(int value) {
    return value >= kWiiAccelMin && value <= kWiiAccelMax;
}

}  // namespace

bool IsValidInputFrame(const WiiInputFrame& frame) {
    if ((frame.buttons & ~kWiiButtonsKnown) != 0) return false;
    if ((frame.extension_buttons & ~kNunchukButtonsKnown) != 0) return false;
    if ((frame.flags & ~kInputFlagsKnown) != 0) return false;
    if (frame.pointer_valid > 1 || frame.nunchuk_present > 1 || frame.motion_plus_present > 1) {
        return false;
    }
    if (frame.pointer_x > kPointerMaxX || frame.pointer_y > kPointerMaxY) return false;
    for (int i = 0; i < 3; ++i) {
        if (!IsAccel(frame.accel[i])) return false;
        if (frame.nunchuk_accel[i] > kWiiAccelMax) return false;
    }
    return true;
}

std::array<uint8_t, kWiiInputFrameWireSize> SerializeInputFrame(const WiiInputFrame& frame) {
    std::array<uint8_t, kWiiInputFrameWireSize> bytes{};
    PutU32(bytes.data() + 0, frame.sequence);
    PutU64(bytes.data() + 4, frame.timestamp_us);
    PutU16(bytes.data() + 12, frame.buttons);
    PutU16(bytes.data() + 14, frame.extension_buttons);
    for (int i = 0; i < 3; ++i) {
        PutU16(bytes.data() + 16 + 2 * i, static_cast<uint16_t>(frame.accel[i]));
        PutU16(bytes.data() + 22 + 2 * i, static_cast<uint16_t>(frame.gyro[i]));
    }
    bytes[28] = frame.pointer_valid;
    bytes[29] = frame.flags;
    PutU16(bytes.data() + 30, frame.pointer_x);
    PutU16(bytes.data() + 32, frame.pointer_y);
    bytes[34] = frame.nunchuk_present;
    bytes[35] = frame.nunchuk_stick_x;
    bytes[36] = frame.nunchuk_stick_y;
    bytes[37] = frame.motion_plus_present;
    for (int i = 0; i < 3; ++i) {
        PutU16(bytes.data() + 38 + 2 * i, frame.nunchuk_accel[i]);
    }
    PutU32(bytes.data() + 44, Fnv1a(bytes.data(), 44));
    return bytes;
}

uint32_t InputFrameChecksum(const WiiInputFrame& frame) {
    const auto bytes = SerializeInputFrame(frame);
    return GetU32(bytes.data() + 44);
}

bool DeserializeInputFrame(const std::array<uint8_t, kWiiInputFrameWireSize>& bytes,
                           WiiInputFrame& out) {
    if (GetU32(bytes.data() + 44) != Fnv1a(bytes.data(), 44)) return false;

    WiiInputFrame frame{};
    frame.sequence = GetU32(bytes.data() + 0);
    frame.timestamp_us = GetU64(bytes.data() + 4);
    frame.buttons = GetU16(bytes.data() + 12);
    frame.extension_buttons = GetU16(bytes.data() + 14);
    for (int i = 0; i < 3; ++i) {
        frame.accel[i] = static_cast<int16_t>(GetU16(bytes.data() + 16 + 2 * i));
        frame.gyro[i] = static_cast<int16_t>(GetU16(bytes.data() + 22 + 2 * i));
    }
    frame.pointer_valid = bytes[28];
    frame.flags = bytes[29];
    frame.pointer_x = GetU16(bytes.data() + 30);
    frame.pointer_y = GetU16(bytes.data() + 32);
    frame.nunchuk_present = bytes[34];
    frame.nunchuk_stick_x = bytes[35];
    frame.nunchuk_stick_y = bytes[36];
    frame.motion_plus_present = bytes[37];
    for (int i = 0; i < 3; ++i) {
        frame.nunchuk_accel[i] = GetU16(bytes.data() + 38 + 2 * i);
    }
    if (!IsValidInputFrame(frame)) return false;
    out = frame;
    return true;
}

}  // namespace wuhu::input
