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
    const Theme& theme = painter.Theme();
    const Rect bounds = Bounds();
    const float diameter = 18.0f;
    const Point center{bounds.X + 2.0f + diameter * 0.5f,
                       bounds.Y + bounds.H * 0.5f};
    painter.FillCircle(center, diameter * 0.5f, theme.Colors.Surface);
    painter.StrokeRoundedRect({center.X - diameter * 0.5f, center.Y - diameter * 0.5f, diameter,
                               diameter},
                              diameter * 0.5f, 1.0f, Checked ? theme.Colors.Primary : theme.Colors.BorderStrong);
    if (Checked) {
        painter.FillCircle(center, diameter * 0.28f, theme.Colors.Primary);
    }
    PaintFocusRing(painter, *this);
    if (!TextValue.empty()) {
        const float fontSize = FontSizeOf(painter, *this);
        auto layout = painter.LayoutText(TextValue, painter.Text().DefaultFont(), fontSize, 0.0f,
                                         rendering::text::TextAlignment::Left, false);
        const float offsetY =
            std::max(0.0f, (bounds.H - layout->Height / painter.Scale()) * 0.5f);
        painter.DrawTextLayout(*layout, {bounds.X + diameter + 10.0f, bounds.Y + offsetY},
                               theme.Colors.TextPrimary);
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
    const float fontSize = FontSizeOfEnv(*this);
    float textWidth = 0.0f;
    if (env.Text != nullptr && !TextValue.empty()) {
        rendering::text::LayoutParams params;
        params.Font = env.Font;
        params.Size = fontSize * env.Scale;
        params.Wrap = false;
        auto layout = env.Text->Layout(TextValue, params);
        const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
        textWidth = layout->Width / scale;
    }
    float width = 28.0f + textWidth;
    if (constrained) {
        width = std::min(width, maxWidth);
    }
    return {width, std::max(20.0f, fontSize * 1.25f)};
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
