#include "wuhu/vr/comfort.h"

#include <cmath>

namespace wuhu::vr {

float SnapTurn::Update(float stick_x, const ComfortSettings& settings) {
    if (!latched_) {
        if (stick_x >= settings.press_threshold) {
            latched_ = true;
            return settings.snap_turn_radians;
        }
        if (stick_x <= -settings.press_threshold) {
            latched_ = true;
            return -settings.snap_turn_radians;
        }
        return 0.0f;
    }
    if (std::fabs(stick_x) <= settings.release_threshold) latched_ = false;
    return 0.0f;
}

void SnapTurn::Reset() {
    latched_ = false;
}

}  // namespace wuhu::vr
