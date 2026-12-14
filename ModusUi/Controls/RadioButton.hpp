#pragma once

#include "../UI/Widget/Widget.hpp"

#include <functional>
#include <string>

namespace modusui::controls {

class RadioButton : public Widget {
public:
    RadioButton() {
        SetName("RadioButton");
        SetFocusable(true);
    }
    explicit RadioButton(std::string text) : TextValue(std::move(text)) {
        SetName("RadioButton");
        SetFocusable(true);
    }
    const char* ClassName() const override { return "RadioButton"; }

    const std::string& Text() const { return TextValue; }
    void SetText(std::string text) {
        TextValue = std::move(text);
        MarkDirty(DirtyText | DirtyLayout | DirtyPaint);
        Yoga().MarkDirty();
    }
    const std::string& GroupName() const { return Group; }
    void SetGroupName(std::string group) { Group = std::move(group); }
    bool IsChecked() const { return Checked; }
    void SetChecked(bool checked);
    void OnChanged(std::function<void(bool)> callback) { ChangedCallback = std::move(callback); }

    void OnPaint(Painter& painter) override;
    bool OnEvent(const Event& event, UiContext& context) override;
    Size MeasureContent(float maxWidth, bool constrained) override;
    bool HasMeasure() const override { return true; }
    AccessibleInfo Accessibility() const override;

private:
    std::string TextValue;
    std::string Group;
    bool Checked = false;
    std::function<void(bool)> ChangedCallback;
};

} // namespace modusui::controls

namespace modusui {
using controls::RadioButton;
}
