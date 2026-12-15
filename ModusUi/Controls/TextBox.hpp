#pragma once

#include "../UI/Widget/Widget.hpp"

#include <functional>
#include <string>

namespace modusui::controls {

class TextBox : public Widget {
public:
    TextBox() {
        SetName("TextBox");
        SetFocusable(true);
    }
    const char* ClassName() const override { return "TextBox"; }

    const std::string& Text() const { return TextValue; }
    void SetText(std::string text);
    std::size_t CursorByte() const { return Cursor; }
    void SetCursorByte(std::size_t byteIndex);
    const std::string& Placeholder() const { return PlaceholderValue; }
    void SetPlaceholder(std::string placeholder) {
        PlaceholderValue = std::move(placeholder);
        MarkDirty(DirtyPaint);
    }
    void SetReadOnly(bool readOnly) { ReadOnly = readOnly; }
    bool IsReadOnly() const { return ReadOnly; }
    void SetSize(ComponentSize size) {
        SizeValue = size;
        MarkDirty(DirtyLayout | DirtyPaint);
        Yoga().MarkDirty();
    }
    ComponentSize GetSize() const { return SizeValue; }
    void OnTextChanged(std::function<void(const std::string&)> callback) {
        TextChangedCallback = std::move(callback);
    }

    void OnPaint(Painter& painter) override;
    bool OnEvent(const Event& event, UiContext& context) override;
    Size MeasureContent(float maxWidth, bool constrained) override;
    bool HasMeasure() const override { return true; }
    AccessibleInfo Accessibility() const override;

private:
    float CaretXFor(const rendering::text::TextLayout& layout) const;
    void EnsureCaretVisible(const rendering::text::TextLayout& layout, float contentWidth);
    std::size_t ByteIndexForX(const rendering::text::TextLayout& layout, float xLogical) const;
    void InsertText(const std::string& text);
    void DeleteSelection();
    bool HasSelection() const { return SelectionAnchor != std::string::npos && SelectionAnchor != Cursor; }
    std::size_t SelectionStart() const {
        return HasSelection() ? std::min(SelectionAnchor, Cursor) : Cursor;
    }
    std::size_t SelectionEnd() const {
        return HasSelection() ? std::max(SelectionAnchor, Cursor) : Cursor;
    }
    void NotifyTextChanged();

    std::string TextValue;
    std::string PlaceholderValue;
    std::size_t Cursor = 0;
    std::size_t SelectionAnchor = std::string::npos;
    float ScrollX = 0.0f;
    bool ReadOnly = false;
    ComponentSize SizeValue = ComponentSize::Medium;
    std::function<void(const std::string&)> TextChangedCallback;
};

} // namespace modusui::controls

namespace modusui {
using controls::TextBox;
}
