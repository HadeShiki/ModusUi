#include "Label.hpp"

#include "ControlPaint.hpp"

#include <algorithm>

namespace modusui::controls {

void Label::SetText(std::string text) {
    if (TextValue == text) {
        return;
    }
    TextValue = std::move(text);
    MarkDirty(DirtyText | DirtyLayout | DirtyPaint);
    Yoga().MarkDirty();
}

Size Label::MeasureContent(float maxWidth, bool constrained) {
    const MeasureEnv& env = GetMeasureEnv();
    const Edges padding = GetStyle().Padding;
    Theme fallback;
    const Theme& theme = env.ThemePtr != nullptr ? *env.ThemePtr : fallback;
    const ResolvedStyle resolved =
        ResolveLabel(theme, RoleValue, VisualStatesOf(*this), GetStyle());
    if (env.Text == nullptr) {
        return {padding.Horizontal(),
                resolved.Text.Size * resolved.Text.LineHeight + padding.Vertical()};
    }
    auto params = MakeLayoutParamsEnv(*this, resolved.Text, constrained ? maxWidth : 0.0f, WrapValue,
                                      AlignmentValue);
    auto layout = env.Text->Layout(TextValue, params);
    const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
    float width = layout->Width / scale + padding.Horizontal();
    if (constrained) {
        width = std::min(width, maxWidth);
    }
    return {width, layout->Height / scale + padding.Vertical()};
}

void Label::OnPaint(Painter& painter) {
    const ResolvedStyle resolved =
        ResolveLabel(painter.Theme(), RoleValue, VisualStatesOf(*this), GetStyle());
    PaintResolved(painter, *this, resolved);
    const Rect bounds = ContentBounds();
    if (bounds.IsEmpty() || TextValue.empty()) {
        return;
    }
    auto layout = painter.LayoutText(TextValue, resolved.Text, FontForStyle(painter, resolved.Text),
                                     bounds.W, AlignmentValue, WrapValue);
    float offsetY = 0.0f;
    if (layout->Lines.size() == 1) {
        offsetY = std::max(0.0f, (bounds.H - layout->Height / painter.Scale()) * 0.5f);
    }
    painter.DrawTextLayout(*layout, {bounds.X, bounds.Y + offsetY}, resolved.Foreground);
}

AccessibleInfo Label::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Label;
    info.Label = TextValue;
    info.Focusable = false;
    return info;
}

} // namespace modusui::controls
