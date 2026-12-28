#pragma once

#include "wuhu/input/wiimote_state.h"

#include <array>
#include <cstdint>

namespace wuhu::input {

inline constexpr float kQuestAccelCountsPerG = 160.0f;
inline constexpr float kQuestGyroCountsPerRadPerSec = 440.0f;

inline constexpr uint8_t kDpadUp = 1u << 0;
inline constexpr uint8_t kDpadDown = 1u << 1;
inline constexpr uint8_t kDpadLeft = 1u << 2;
inline constexpr uint8_t kDpadRight = 1u << 3;
inline constexpr uint8_t kDpadKnown = kDpadUp | kDpadDown | kDpadLeft | kDpadRight;

// One tracked controller sample. Vectors must already be expressed in Wii
// Remote body axes; the coordinate transform from OpenXR space belongs to the
// Quest input layer. pointer_uv is -1..1, with +u right and +v up.
struct HandSample {
    bool active = false;
    bool primary = false;
    bool secondary = false;
    bool menu = false;
    bool system = false;
    bool home = false;
    bool one = false;
    bool two = false;
    bool stick_click = false;
    bool recenter = false;
    uint8_t dpad = 0;

    bool pointer_valid = false;
    std::array<float, 2> pointer_uv{0.0f, 0.0f};

    float trigger = 0.0f;
    float grip = 0.0f;
    float stick_x = 0.0f;
    float stick_y = 0.0f;

    std::array<float, 3> proper_accel_g{0.0f, 0.0f, 0.0f};
    std::array<float, 3> angular_velocity_rad_s{0.0f, 0.0f, 0.0f};
};

struct MappingSettings {
    ControllerMode mode = ControllerMode::SingleWiimote;
    bool left_handed = false;
};

WiiInputFrame MapQuestControllers(const HandSample& right, const HandSample& left,
                                  const MappingSettings& settings, uint32_t sequence,
                                  uint64_t timestamp_us);

}  // namespace wuhu::input
