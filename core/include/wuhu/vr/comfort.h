#pragma once

namespace wuhu::vr {

struct ComfortSettings {
    float snap_turn_radians = 0.5235988f;  // 30 degrees
    float press_threshold = 0.65f;
    float release_threshold = 0.30f;
};

// One turn step per stick push. Positive stick_x produces a positive step.
class SnapTurn {
public:
    float Update(float stick_x, const ComfortSettings& settings);
    void Reset();

private:
    bool latched_ = false;
};

}  // namespace wuhu::vr
