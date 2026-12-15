#include "RadioButton.hpp"

#include "ControlPaint.hpp"

#include <algorithm>

namespace modusui::controls {

void RadioButton::SetChecked(bool checked) {
    if (Checked == checked) {
        return;
    }
    Checked = checked;
    MarkDirty(DirtyPaint);
    if (checked && Parent() != nullptr) {
        for (auto& siblingObject : Parent()->MutableChildren()) {
            auto* sibling = AsWidget(siblingObject.get());
            if (sibling == nullptr || sibling == this) {
                continue;
            }
            if (auto* radio = dynamic_cast<RadioButton*>(sibling)) {
                if (radio->GroupName() == Group && radio->IsChecked()) {
                    radio->Checked = false;
                    radio->MarkDirty(DirtyPaint);
                }
            }
        }
    }
    if (ChangedCallback) {
        ChangedCallback(checked);
    }
}

void RadioButton::OnPaint(Painter& painter) {
    const ResolvedStyle resolved =
        ResolveRadio(painter.Theme(), VisualStatesOf(*this), Checked, GetStyle());
    const Rect bounds = Bounds();
    const float diameter = resolved.BoxSize;
    const Point center{bounds.X + 2.0f + diameter * 0.5f, bounds.Y + bounds.H * 0.5f};
    painter.FillCircle(center, diameter * 0.5f, resolved.Background);
    if (resolved.BorderWidth > 0.0f) {
        painter.StrokeRoundedRect(
            {center.X - diameter * 0.5f, center.Y - diameter * 0.5f, diameter, diameter},
            diameter * 0.5f, resolved.BorderWidth, resolved.BorderColor);
    }
    if (Checked && resolved.Accent.A > 0.0f) {
        painter.FillCircle(center, diameter * resolved.InnerRatio, resolved.Accent);
    }
    PaintFocusRing(painter, *this, resolved);
    if (!TextValue.empty()) {
        auto layout = painter.LayoutText(TextValue, resolved.Text,
                                         FontForStyle(painter, resolved.Text), 0.0f,
                                         rendering::text::TextAlignment::Left, false);
        const float offsetY =
            std::max(0.0f, (bounds.H - layout->Height / painter.Scale()) * 0.5f);
        painter.DrawTextLayout(*layout,
                               {bounds.X + 2.0f + diameter + resolved.Gap, bounds.Y + offsetY},
                               resolved.Foreground);
    }
}

bool RadioButton::OnEvent(const Event& event, UiContext& context) {
    (void)context;
    if (!IsEnabled()) {
        return false;
    }
    if (const auto* button = std::get_if<MouseButtonEvent>(&event)) {
        if (button->Button == 0 && !button->Down && IsPressed() &&
            Bounds().Contains(button->Position)) {
            SetChecked(true);
            return true;
        }
        return button->Button == 0 && button->Down && Bounds().Contains(button->Position);
    }
    if (const auto* key = std::get_if<KeyEvent>(&event)) {
        if ((key->Code == Key::Space || key->Code == Key::Enter) && key->Action == KeyPress &&
            HasFocus()) {
            SetChecked(true);
            return true;
        }
    }
    return false;
}

Size RadioButton::MeasureContent(float maxWidth, bool constrained) {
    const MeasureEnv& env = GetMeasureEnv();
    Theme fallback;
    const Theme& theme = env.ThemePtr != nullptr ? *env.ThemePtr : fallback;
    const ResolvedStyle resolved =
        ResolveRadio(theme, VisualStatesOf(*this), Checked, GetStyle());
    float textWidth = 0.0f;
    float textHeight = resolved.Text.Size * resolved.Text.LineHeight;
    if (env.Text != nullptr && !TextValue.empty()) {
        auto params = MakeLayoutParamsEnv(*this, resolved.Text, 0.0f, false);
        auto layout = env.Text->Layout(TextValue, params);
        const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
        textWidth = layout->Width / scale;
        textHeight = layout->Height / scale;
    }
    float width = 2.0f + resolved.BoxSize + resolved.Gap + textWidth;
    if (constrained) {
        width = std::min(width, maxWidth);
    }
    return {width, std::max(resolved.BoxSize + 2.0f, textHeight)};
}

AccessibleInfo RadioButton::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::RadioButton;
    info.Label = TextValue;
    info.Checked = Checked;
    info.Focusable = IsFocusable();
    return info;
}

} // namespace modusui::controls
