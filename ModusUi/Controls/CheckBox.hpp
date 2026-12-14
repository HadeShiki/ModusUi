#pragma once

#include "../Core/Object/ObservableValue.hpp"
#include "../UI/Widget/Widget.hpp"

#include <functional>
#include <string>

namespace modusui::controls {

class CheckBox : public Widget {
public:
    CheckBox() {
        SetName("CheckBox");
        SetFocusable(true);
    }
    explicit CheckBox(std::string text) : TextValue(std::move(text)) {
        SetName("CheckBox");
        SetFocusable(true);
    }
    const char* ClassName() const override { return "CheckBox"; }

    const std::string& Text() const { return TextValue; }
    void SetText(std::string text) {
        TextValue = std::move(text);
        MarkDirty(DirtyText | DirtyLayout | DirtyPaint);
        Yoga().MarkDirty();
    }
    bool IsChecked() const { return Checked; }
    void SetChecked(bool checked);
    void OnChanged(std::function<void(bool)> callback) { ChangedCallback = std::move(callback); }
    void BindChecked(ObservableValue<bool>& source);

    void OnPaint(Painter& painter) override;
    bool OnEvent(const Event& event, UiContext& context) override;
    Size MeasureContent(float maxWidth, bool constrained) override;
    bool HasMeasure() const override { return true; }
    AccessibleInfo Accessibility() const override;

private:
    std::string TextValue;
    bool Checked = false;
    ObservableValue<bool>* BoundSource = nullptr;
    std::function<void(bool)> ChangedCallback;
};

} // namespace modusui::controls

namespace modusui {
using controls::CheckBox;
}
