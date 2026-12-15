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
    const Theme& theme = painter.Theme();
    const Rect bounds = Bounds();
    const float boxSize = 18.0f;
    const float boxY = bounds.Y + std::max(0.0f, (bounds.H - boxSize) * 0.5f);
    Rect box{bounds.X + 2.0f, boxY, boxSize, boxSize};
    const Color boxBg = Checked ? theme.Colors.Primary : theme.Colors.Surface;
    painter.FillRoundedRect(box, 4.0f, boxBg);
    painter.StrokeRoundedRect(box, 4.0f, 1.0f, Checked ? theme.Colors.Primary : theme.Colors.BorderStrong);
    if (Checked) {
        const Point left{box.X + 4.0f, box.Y + box.H * 0.55f};
        const Point mid{box.X + box.W * 0.42f, box.Y + box.H * 0.78f};
        const Point right{box.X + box.W - 4.0f, box.Y + box.H * 0.28f};
        painter.DrawLine(left, mid, 2.0f, theme.Colors.OnPrimary);
        painter.DrawLine(mid, right, 2.0f, theme.Colors.OnPrimary);
    }
    PaintFocusRing(painter, *this);
    if (!TextValue.empty()) {
        const Rect textBounds{bounds.X + boxSize + 10.0f, bounds.Y, bounds.W - boxSize - 12.0f,
                              bounds.H};
        const float fontSize = FontSizeOf(painter, *this);
        auto layout = painter.LayoutText(TextValue, painter.Text().DefaultFont(), fontSize, 0.0f,
                                         rendering::text::TextAlignment::Left, false);
        const float offsetY =
            std::max(0.0f, (bounds.H - layout->Height / painter.Scale()) * 0.5f);
        painter.DrawTextLayout(*layout, {textBounds.X, bounds.Y + offsetY}, theme.Colors.TextPrimary);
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
    const float height = std::max(20.0f, fontSize * 1.25f);
    float width = 28.0f + textWidth;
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
