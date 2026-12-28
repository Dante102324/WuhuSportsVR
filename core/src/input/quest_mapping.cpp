#include "wuhu/input/quest_mapping.h"

#include <cmath>

namespace wuhu::input {
namespace {

float ClampFloat(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

int ClampInt(long value, int low, int high) {
    if (value < low) return low;
    if (value > high) return high;
    return static_cast<int>(value);
}

int16_t AccelFromG(float g) {
    const long value = std::lround(kWiiAccelRest + g * kQuestAccelCountsPerG);
    return static_cast<int16_t>(ClampInt(value, kWiiAccelMin, kWiiAccelMax));
}

int16_t GyroFromRad(float radians_per_second) {
    const long value = std::lround(radians_per_second * kQuestGyroCountsPerRadPerSec);
    return static_cast<int16_t>(ClampInt(value, -32767, 32767));
}

uint8_t StickFromAxis(float axis) {
    const long value = std::lround(128.0f + ClampFloat(axis, -1.0f, 1.0f) * 127.0f);
    return static_cast<uint8_t>(ClampInt(value, 0, 255));
}

}  // namespace

WiiInputFrame MapQuestControllers(const HandSample& right, const HandSample& left,
                                  const MappingSettings& settings, uint32_t sequence,
                                  uint64_t timestamp_us) {
    WiiInputFrame frame{};
    frame.sequence = sequence;
    frame.timestamp_us = timestamp_us;

    const HandSample& wiimote = settings.left_handed ? left : right;
    const HandSample& nunchuk = settings.left_handed ? right : left;
    if (!wiimote.active) return frame;

    uint16_t buttons = 0;
    if (wiimote.primary) buttons |= kWiiButtonA;
    if (wiimote.secondary || wiimote.trigger >= 0.5f) buttons |= kWiiButtonB;
    if (wiimote.one) buttons |= kWiiButtonOne;
    if (wiimote.two) buttons |= kWiiButtonTwo;
    if (wiimote.menu) buttons |= kWiiButtonPlus;
    if (wiimote.system) buttons |= kWiiButtonMinus;
    if (wiimote.home) buttons |= kWiiButtonHome;
    if (wiimote.dpad & kDpadUp) buttons |= kWiiButtonUp;
    if (wiimote.dpad & kDpadDown) buttons |= kWiiButtonDown;
    if (wiimote.dpad & kDpadLeft) buttons |= kWiiButtonLeft;
    if (wiimote.dpad & kDpadRight) buttons |= kWiiButtonRight;
    frame.buttons = buttons;

    for (int i = 0; i < 3; ++i) {
        frame.accel[i] = AccelFromG(wiimote.proper_accel_g[i]);
        frame.gyro[i] = GyroFromRad(wiimote.angular_velocity_rad_s[i]);
    }
    frame.motion_plus_present = 1;

    if (wiimote.pointer_valid) {
        const float u = ClampFloat(wiimote.pointer_uv[0], -1.0f, 1.0f);
        const float v = ClampFloat(wiimote.pointer_uv[1], -1.0f, 1.0f);
        frame.pointer_valid = 1;
        frame.pointer_x = static_cast<uint16_t>(ClampInt(
            std::lround((u + 1.0f) * 0.5f * static_cast<float>(kPointerMaxX)), 0, kPointerMaxX));
        frame.pointer_y = static_cast<uint16_t>(ClampInt(
            std::lround((0.5f - 0.5f * v) * static_cast<float>(kPointerMaxY)), 0, kPointerMaxY));
    }

    if (settings.mode == ControllerMode::WiimoteAndNunchuk && nunchuk.active) {
        frame.nunchuk_present = 1;
        uint16_t extension = 0;
        if (nunchuk.trigger >= 0.5f) extension |= kNunchukButtonZ;
        if (nunchuk.grip >= 0.5f || nunchuk.stick_click) extension |= kNunchukButtonC;
        frame.extension_buttons = extension;
        frame.nunchuk_stick_x = StickFromAxis(nunchuk.stick_x);
        frame.nunchuk_stick_y = StickFromAxis(nunchuk.stick_y);
        for (int i = 0; i < 3; ++i) {
            const int value = AccelFromG(nunchuk.proper_accel_g[i]);
            frame.nunchuk_accel[i] = static_cast<uint16_t>(value);
        }
    }

    if (wiimote.recenter) frame.flags |= kInputFlagRecenter;
    return frame;
}

}  // namespace wuhu::input
