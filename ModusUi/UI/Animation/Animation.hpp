#pragma once

#include "../../Core/Object/BasicTypes.hpp"

#include <algorithm>
#include <cmath>
#include <functional>

namespace modusui::ui {

enum class Easing { Linear, EaseOut, EaseInOut };

inline float ApplyEasing(Easing easing, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    switch (easing) {
        case Easing::Linear:
            return t;
        case Easing::EaseOut:
            return 1.0f - std::pow(1.0f - t, 3.0f);
        case Easing::EaseInOut:
            return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
    }
    return t;
}

class Animation {
public:
    Animation(float from, float to, double durationSeconds, Easing easing,
              std::function<void(float)> onUpdate)
        : From(from), To(to), Duration(durationSeconds), EasingValue(easing),
          OnUpdate(std::move(onUpdate)) {}

    bool Tick(double deltaSeconds) {
        Elapsed += deltaSeconds;
        const float t = Duration > 0.0 ? static_cast<float>(Elapsed / Duration) : 1.0f;
        const float eased = ApplyEasing(EasingValue, t);
        current = From + (To - From) * eased;
        if (OnUpdate) {
            OnUpdate(current);
        }
        return t < 1.0f;
    }

    float Value() const { return current; }
    bool IsFinished() const { return Duration <= 0.0 || Elapsed >= Duration; }

private:
    float From;
    float To;
    double Duration;
    double Elapsed = 0.0;
    Easing EasingValue;
    std::function<void(float)> OnUpdate;
    float current = 0.0f;
};

} // namespace modusui::ui
