#pragma once

#include "../UI/Widget/Widget.hpp"

#include <functional>
#include <string>

namespace modusui::controls {

class TextArea : public Widget {
public:
    TextArea() {
        SetName("TextArea");
        SetFocusable(true);
    }
    const char* ClassName() const override { return "TextArea"; }

    const std::string& Text() const { return TextValue; }
    void SetText(std::string text);
    std::size_t CursorByte() const { return Cursor; }
    void OnTextChanged(std::function<void(const std::string&)> callback) {
        TextChangedCallback = std::move(callback);
    }
    void SetSize(ComponentSize size) {
        SizeValue = size;
        MarkDirty(DirtyLayout | DirtyPaint);
        Yoga().MarkDirty();
    }
    ComponentSize GetSize() const { return SizeValue; }

    void OnPaint(Painter& painter) override;
    bool OnEvent(const Event& event, UiContext& context) override;
    Size MeasureContent(float maxWidth, bool constrained) override;
    bool HasMeasure() const override { return true; }
    AccessibleInfo Accessibility() const override;

private:
    void NotifyTextChanged();
    std::string TextValue;
    std::size_t Cursor = 0;
    float ScrollY = 0.0f;
    ComponentSize SizeValue = ComponentSize::Medium;
    std::function<void(const std::string&)> TextChangedCallback;
};

} // namespace modusui::controls

namespace modusui {
using controls::TextArea;
}
