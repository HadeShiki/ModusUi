#include "CheckBox.hpp"

#include "ControlPaint.hpp"

#include <algorithm>

namespace modusui::controls {

void CheckBox::SetChecked(bool checked) {
    if (Checked == checked) {
        return;
    }
    Checked = checked;
    MarkDirty(DirtyPaint);
    if (BoundSource != nullptr) {
        BoundSource->Set(checked);
    }
    if (ChangedCallback) {
        ChangedCallback(checked);
    }
}

void CheckBox::BindChecked(ObservableValue<bool>& source) {
    BoundSource = &source;
    SetChecked(source.Get());
    source.Subscribe([this](const bool& value) {
        if (Checked != value) {
            Checked = value;
            MarkDirty(DirtyPaint);
        }
    });
}

void CheckBox::OnPaint(Painter& painter) {
    const ResolvedStyle resolved =
        ResolveCheckBox(painter.Theme(), VisualStatesOf(*this), Checked, GetStyle());
    const Rect bounds = Bounds();
    const float boxSize = resolved.BoxSize;
    const float boxY = bounds.Y + std::max(0.0f, (bounds.H - boxSize) * 0.5f);
    Rect box{bounds.X + 2.0f, boxY, boxSize, boxSize};
    const float radius = ClampRadius(resolved.CornerRadius, box);
    painter.FillRoundedRect(box, radius, resolved.Fill);
    if (resolved.BorderWidth > 0.0f) {
        painter.StrokeRoundedRect(box.Inset(resolved.BorderWidth * 0.5f), radius,
                                  resolved.BorderWidth, resolved.BorderColor);
    }
    if (Checked && resolved.Accent.A > 0.0f) {
        const Point left{box.X + box.W * 0.22f, box.Y + box.H * 0.55f};
        const Point mid{box.X + box.W * 0.42f, box.Y + box.H * 0.78f};
        const Point right{box.X + box.W * 0.82f, box.Y + box.H * 0.28f};
        painter.DrawLine(left, mid, resolved.Stroke, resolved.Accent);
        painter.DrawLine(mid, right, resolved.Stroke, resolved.Accent);
    }
    PaintFocusRing(painter, *this, resolved);
    if (!TextValue.empty()) {
        const float textX = bounds.X + 2.0f + boxSize + resolved.Gap;
        auto layout = painter.LayoutText(TextValue, resolved.Text,
                                         FontForStyle(painter, resolved.Text), 0.0f,
                                         rendering::text::TextAlignment::Left, false);
        const float offsetY =
            std::max(0.0f, (bounds.H - layout->Height / painter.Scale()) * 0.5f);
        painter.DrawTextLayout(*layout, {textX, bounds.Y + offsetY}, resolved.Foreground);
    }
}

bool CheckBox::OnEvent(const Event& event, UiContext& context) {
    (void)context;
    if (!IsEnabled()) {
        return false;
    }
    if (const auto* button = std::get_if<MouseButtonEvent>(&event)) {
        if (button->Button == 0 && !button->Down && IsPressed() &&
            Bounds().Contains(button->Position)) {
            SetChecked(!Checked);
            return true;
        }
        return button->Button == 0 && button->Down && Bounds().Contains(button->Position);
    }
    if (const auto* key = std::get_if<KeyEvent>(&event)) {
        if ((key->Code == Key::Space || key->Code == Key::Enter) && key->Action == KeyPress &&
            HasFocus()) {
            SetChecked(!Checked);
            return true;
        }
    }
    return false;
}

Size CheckBox::MeasureContent(float maxWidth, bool constrained) {
    const MeasureEnv& env = GetMeasureEnv();
    Theme fallback;
    const Theme& theme = env.ThemePtr != nullptr ? *env.ThemePtr : fallback;
    const ResolvedStyle resolved =
        ResolveCheckBox(theme, VisualStatesOf(*this), Checked, GetStyle());
    float textWidth = 0.0f;
    float textHeight = resolved.Text.Size * resolved.Text.LineHeight;
    if (env.Text != nullptr && !TextValue.empty()) {
        auto params = MakeLayoutParamsEnv(*this, resolved.Text, 0.0f, false);
        auto layout = env.Text->Layout(TextValue, params);
        const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
        textWidth = layout->Width / scale;
        textHeight = layout->Height / scale;
    }
    const float height = std::max(resolved.BoxSize + 2.0f, textHeight);
    float width = 2.0f + resolved.BoxSize + resolved.Gap + textWidth;
    if (constrained) {
        width = std::min(width, maxWidth);
    }
    return {width, height};
}

AccessibleInfo CheckBox::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::CheckBox;
    info.Label = TextValue;
    info.Checked = Checked;
    info.Focusable = IsFocusable();
    return info;
}

} // namespace modusui::controls
