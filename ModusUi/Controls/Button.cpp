#include "Button.hpp"

#include "ControlPaint.hpp"

#include <algorithm>

namespace modusui::controls {

void Button::OnPaint(Painter& painter) {
    const ResolvedStyle resolved =
        ResolveButton(painter.Theme(), VariantValue, SizeValue, VisualStatesOf(*this), GetStyle());
    PaintResolved(painter, *this, resolved);

    const Rect bounds = ContentBounds();
    if (bounds.IsEmpty() || TextValue.empty()) {
        return;
    }
    auto layout = painter.LayoutText(TextValue, resolved.Text, FontForStyle(painter, resolved.Text),
                                     0.0f, rendering::text::TextAlignment::Left, false);
    const float textH = layout->Height / painter.Scale();
    const float offsetY = std::max(0.0f, (bounds.H - textH) * 0.5f);
    const float offsetX = std::max(0.0f, (bounds.W - layout->Width / painter.Scale()) * 0.5f);
    painter.DrawTextLayout(*layout, {bounds.X + offsetX, bounds.Y + offsetY}, resolved.Foreground);
}

bool Button::OnEvent(const Event& event, UiContext& context) {
    (void)context;
    if (!IsEnabled()) {
        return false;
    }
    if (const auto* button = std::get_if<MouseButtonEvent>(&event)) {
        if (button->Button == 0 && !button->Down && IsPressed() &&
            Bounds().Contains(button->Position)) {
            InvokeClick();
            return true;
        }
        if (button->Button == 0 && button->Down && Bounds().Contains(button->Position)) {
            return true;
        }
    }
    if (const auto* key = std::get_if<KeyEvent>(&event)) {
        if ((key->Code == Key::Enter || key->Code == Key::Space) && key->Action == KeyPress &&
            HasFocus()) {
            InvokeClick();
            return true;
        }
    }
    return false;
}

Size Button::MeasureContent(float maxWidth, bool constrained) {
    const MeasureEnv& env = GetMeasureEnv();
    Theme fallback;
    const Theme& theme = env.ThemePtr != nullptr ? *env.ThemePtr : fallback;
    const ResolvedStyle resolved =
        ResolveButton(theme, VariantValue, SizeValue, VisualStatesOf(*this), GetStyle());
    const Edges padding = PaddingOr(*this, resolved.Padding);
    float textWidth = 0.0f;
    float textHeight = resolved.Text.Size * resolved.Text.LineHeight;
    if (env.Text != nullptr && !TextValue.empty()) {
        auto params = MakeLayoutParamsEnv(*this, resolved.Text, 0.0f, false);
        auto layout = env.Text->Layout(TextValue, params);
        const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
        textWidth = layout->Width / scale;
        textHeight = layout->Height / scale;
    }
    float width = textWidth + padding.Horizontal();
    if (constrained) {
        width = std::min(width, maxWidth);
    }
    return {width, std::max(textHeight + padding.Vertical(), resolved.MinHeight)};
}

AccessibleInfo Button::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Button;
    info.Label = TextValue;
    info.Focusable = IsFocusable();
    return info;
}

} // namespace modusui::controls
