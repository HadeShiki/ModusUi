#pragma once

#include "../UI/Widget/Widget.hpp"

#include <string>

namespace modusui::controls {

class Label : public Widget {
public:
    Label() { SetName("Label"); }
    explicit Label(std::string text) : TextValue(std::move(text)) { SetName("Label"); }
    const char* ClassName() const override { return "Label"; }

    const std::string& Text() const { return TextValue; }
    void SetText(std::string text);
    void SetAlignment(rendering::text::TextAlignment alignment) {
        AlignmentValue = alignment;
        MarkDirty(DirtyText | DirtyLayout | DirtyPaint);
    }
    void SetWrap(bool wrap) {
        WrapValue = wrap;
        MarkDirty(DirtyText | DirtyLayout | DirtyPaint);
    }
    void SetTypographyRole(TypographyRole role) {
        RoleValue = role;
        MarkDirty(DirtyText | DirtyLayout | DirtyPaint);
        Yoga().MarkDirty();
    }
    TypographyRole TypographyRoleValue() const { return RoleValue; }

    void OnPaint(Painter& painter) override;
    Size MeasureContent(float maxWidth, bool constrained) override;
    bool HasMeasure() const override { return true; }
    AccessibleInfo Accessibility() const override;

private:
    std::string TextValue;
    rendering::text::TextAlignment AlignmentValue = rendering::text::TextAlignment::Left;
    bool WrapValue = true;
    TypographyRole RoleValue = TypographyRole::Body;
};

} // namespace modusui::controls

namespace modusui {
using controls::Label;
}
