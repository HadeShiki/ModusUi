#pragma once

#include "../Core/Object/ObservableValue.hpp"
#include "../UI/Widget/Widget.hpp"

#include <algorithm>
#include <functional>

namespace modusui::controls {

class Slider : public Widget {
public:
    Slider() {
        SetName("Slider");
        SetFocusable(true);
    }
    const char* ClassName() const override { return "Slider"; }

    double Minimum() const { return MinValue; }
    double Maximum() const { return MaxValue; }
    double Value() const { return CurrentValue; }
    void SetRange(double minimum, double maximum) {
        MinValue = minimum;
        MaxValue = std::max(minimum, maximum);
        SetValue(CurrentValue);
    }
    void SetValue(double value);
    void OnChanged(std::function<void(double)> callback) { ChangedCallback = std::move(callback); }
    void BindValue(ObservableValue<double>& source);

    void OnPaint(Painter& painter) override;
    bool OnEvent(const Event& event, UiContext& context) override;
    Size MeasureContent(float maxWidth, bool constrained) override;
    bool HasMeasure() const override { return true; }
    AccessibleInfo Accessibility() const override;

private:
    double ValueFromPosition(float x) const;
    Rect TrackRect() const;

    double MinValue = 0.0;
    double MaxValue = 1.0;
    double CurrentValue = 0.0;
    ObservableValue<double>* BoundSource = nullptr;
    std::function<void(double)> ChangedCallback;
};

} // namespace modusui::controls

namespace modusui {
using controls::Slider;
}
