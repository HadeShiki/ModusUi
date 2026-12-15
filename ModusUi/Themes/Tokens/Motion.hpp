#pragma once

#include "../../UI/Animation/Animation.hpp"

namespace modusui {

struct MotionTokens {
    float Fast = 0.12f;
    float Normal = 0.20f;
    float Slow = 0.32f;
    ui::Easing FastEasing = ui::Easing::EaseOut;
    ui::Easing NormalEasing = ui::Easing::EaseInOut;
    ui::Easing SlowEasing = ui::Easing::EaseInOut;

    bool operator==(const MotionTokens&) const = default;
};

} // namespace modusui
