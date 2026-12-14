#include "Button.hpp"

#include "ControlPaint.hpp"

#include <algorithm>

namespace modusui::controls {

Color Button::BackgroundFor(const Theme& theme) const {
    Color base = VariantValue == ButtonVariant::Primary    ? theme.Accent
                 : VariantValue == ButtonVariant::Secondary ? theme.SurfaceAlt
                                                            : Color::Transparent();
    if (!IsEnabled()) {
        return WithAlpha(theme.SurfaceAlt, 0.55f);
    }
    if (IsPressed()) {
        return Darken(base, 0.18f);
    }
    if (IsHovered() || HasFocus()) {
        return VariantValue == ButtonVariant::Ghost ? theme.SurfaceAlt : Darken(base, -0.08f);
    }
    return base;
}

Color Button::TextColorFor(Painter& painter) const {
    const Style& style = GetStyle();
    if (style.TextColor.has_value()) {
        return *style.TextColor;
    }
    if (!IsEnabled()) {
        return painter.Theme().TextMuted;
    }
    return VariantValue == ButtonVariant::Primary ? painter.Theme().AccentText
                                                  : painter.Theme().Text;
}

void Button::OnPaint(Painter& painter) {
    const Theme& theme = painter.Theme();
    const Color background = BackgroundFor(theme);
    if (background.A > 0.0f) {
        PaintBackground(painter, *this, background);
    } else {
        PaintBorderOnly(painter, *this, theme.Border, theme.BorderWidth);
    }
    PaintFocusRing(painter, *this);

    const Rect bounds = ContentBounds();
    if (bounds.IsEmpty() || TextValue.empty()) {
        return;
    }
    const float fontSize = FontSizeOf(painter, *this);
    auto layout = painter.LayoutText(TextValue, painter.Text().DefaultFont(), fontSize, 0.0f,
                                     rendering::text::TextAlignment::Left, false);
    const float textH = layout->Height / painter.Scale();
    const float offsetY = std::max(0.0f, (bounds.H - textH) * 0.5f);
    const float offsetX = std::max(0.0f, (bounds.W - layout->Width / painter.Scale()) * 0.5f);
    painter.DrawTextLayout(*layout, {bounds.X + offsetX, bounds.Y + offsetY}, TextColorFor(painter));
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
    const Edges padding = PaddingOr(*this, {14.0f, 7.0f, 14.0f, 7.0f});
    const float fontSize = FontSizeOfEnv(*this);
    float textWidth = 0.0f;
    float textHeight = fontSize * 1.25f;
    if (env.Text != nullptr && !TextValue.empty()) {
        rendering::text::LayoutParams params;
        params.Font = env.Font;
        params.Size = fontSize * env.Scale;
        params.Wrap = false;
        auto layout = env.Text->Layout(TextValue, params);
        const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
        textWidth = layout->Width / scale;
        textHeight = layout->Height / scale;
    }
    float width = textWidth + padding.Horizontal();
    if (constrained) {
        width = std::min(width, maxWidth);
    }
    const float minHeight =
        env.ThemePtr != nullptr ? env.ThemePtr->ControlHeight : fontSize * 1.25f;
    return {width, std::max(textHeight + padding.Vertical(), minHeight)};
}

AccessibleInfo Button::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Button;
    info.Label = TextValue;
    info.Focusable = IsFocusable();
    return info;
}

} // namespace modusui::controls
