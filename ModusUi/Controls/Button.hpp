#pragma once

#include "../UI/Widget/Widget.hpp"

#include <functional>
#include <string>

namespace modusui::controls {

enum class ButtonVariant { Primary, Secondary, Ghost };

class Button : public Widget {
public:
    Button() {
        SetName("Button");
        SetFocusable(true);
    }
    explicit Button(std::string text) : TextValue(std::move(text)) {
        SetName("Button");
        SetFocusable(true);
    }
    const char* ClassName() const override { return "Button"; }

    const std::string& Text() const { return TextValue; }
    void SetText(std::string text) {
        TextValue = std::move(text);
        MarkDirty(DirtyText | DirtyLayout | DirtyPaint);
        Yoga().MarkDirty();
    }
    void SetVariant(ButtonVariant variant) {
        VariantValue = variant;
        MarkDirty(DirtyPaint);
    }
    ButtonVariant Variant() const { return VariantValue; }
    void OnClick(std::function<void()> callback) { ClickCallback = std::move(callback); }
    void InvokeClick() {
        if (ClickCallback) {
            ClickCallback();
        }
    }

    void OnPaint(Painter& painter) override;
    bool OnEvent(const Event& event, UiContext& context) override;
    Size MeasureContent(float maxWidth, bool constrained) override;
    bool HasMeasure() const override { return true; }
    AccessibleInfo Accessibility() const override;

private:
    Color BackgroundFor(const Theme& theme) const;
    Color TextColorFor(Painter& painter) const;

    std::string TextValue;
    ButtonVariant VariantValue = ButtonVariant::Primary;
    std::function<void()> ClickCallback;
};

} // namespace modusui::controls

namespace modusui {
using controls::Button;
using controls::ButtonVariant;
}
