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
    const float fontSize = FontSizeOfEnv(*this);
    if (env.Text == nullptr) {
        return {padding.Horizontal(), fontSize * 1.25f + padding.Vertical()};
    }
    rendering::text::LayoutParams params;
    params.Font = env.Font;
    params.Size = fontSize * env.Scale;
    params.MaxWidth = constrained ? maxWidth * env.Scale : 0.0f;
    params.Wrap = WrapValue;
    auto layout = env.Text->Layout(TextValue, params);
    const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
    float width = layout->Width / scale + padding.Horizontal();
    if (constrained) {
        width = std::min(width, maxWidth);
    }
    return {width, layout->Height / scale + padding.Vertical()};
}

void Label::OnPaint(Painter& painter) {
    const Style& style = GetStyle();
    if (style.Background.has_value()) {
        PaintBackground(painter, *this, *style.Background);
    }
    const Rect bounds = ContentBounds();
    if (bounds.IsEmpty() || TextValue.empty()) {
        return;
    }
    const float fontSize = FontSizeOf(painter, *this);
    auto layout = painter.LayoutText(TextValue, painter.Text().DefaultFont(), fontSize, bounds.W,
                                     AlignmentValue, WrapValue);
    float offsetY = 0.0f;
    if (layout->Lines.size() == 1) {
        offsetY = std::max(0.0f, (bounds.H - layout->Height / painter.Scale()) * 0.5f);
    }
    const Color color = style.TextColor.has_value() ? *style.TextColor : painter.Theme().Colors.TextPrimary;
    painter.DrawTextLayout(*layout, {bounds.X, bounds.Y + offsetY}, color);
}

AccessibleInfo Label::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Label;
    info.Label = TextValue;
    info.Focusable = false;
    return info;
}

} // namespace modusui::controls
