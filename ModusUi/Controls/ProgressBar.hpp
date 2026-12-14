#pragma once

#include "../UI/Widget/Widget.hpp"

#include <algorithm>

namespace modusui::controls {

class ProgressBar : public Widget {
public:
    ProgressBar() { SetName("ProgressBar"); }
    const char* ClassName() const override { return "ProgressBar"; }

    double Value() const { return CurrentValue; }
    void SetValue(double value) {
        const double clamped = std::clamp(value, 0.0, 1.0);
        if (clamped == CurrentValue) {
            return;
        }
        CurrentValue = clamped;
        MarkDirty(DirtyPaint);
    }

    void OnPaint(Painter& painter) override;
    Size MeasureContent(float, bool) override { return {160.0f, 18.0f}; }
    bool HasMeasure() const override { return true; }
    AccessibleInfo Accessibility() const override;

private:
    double CurrentValue = 0.0;
};

} // namespace modusui::controls

namespace modusui {
using controls::ProgressBar;
}
