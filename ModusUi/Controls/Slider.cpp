#include "Slider.hpp"

#include "ControlPaint.hpp"

#include <algorithm>

namespace modusui::controls {
namespace {
float CenterX(const Rect& track, float fraction) {
    return track.X + track.W * fraction;
}
} // namespace

Rect Slider::TrackRect() const {
    const Rect bounds = Bounds();
    const float trackHeight = 6.0f;
    return {bounds.X + 9.0f, bounds.Y + (bounds.H - trackHeight) * 0.5f,
            std::max(0.0f, bounds.W - 18.0f), trackHeight};
}

double Slider::ValueFromPosition(float x) const {
    const Rect track = TrackRect();
    if (track.W <= 0.0f) {
        return MinValue;
    }
    const double t = std::clamp(static_cast<double>((x - track.X) / track.W), 0.0, 1.0);
    return MinValue + t * (MaxValue - MinValue);
}

void Slider::SetValue(double value) {
    const double clamped = std::clamp(value, MinValue, MaxValue);
    if (clamped == CurrentValue) {
        return;
    }
    CurrentValue = clamped;
    MarkDirty(DirtyPaint);
    if (BoundSource != nullptr) {
        BoundSource->Set(clamped);
    }
    if (ChangedCallback) {
        ChangedCallback(clamped);
    }
}

void Slider::BindValue(ObservableValue<double>& source) {
    BoundSource = &source;
    SetValue(source.Get());
    source.Subscribe([this](const double& value) {
        if (CurrentValue != value) {
            CurrentValue = std::clamp(value, MinValue, MaxValue);
            MarkDirty(DirtyPaint);
        }
    });
}

void Slider::OnPaint(Painter& painter) {
    const Theme& theme = painter.Theme();
    PaintFocusRing(painter, *this);
    const Rect track = TrackRect();
    painter.FillRoundedRect(track, track.H * 0.5f, theme.Colors.SurfaceVariant);
    const double range = MaxValue - MinValue;
    const float fraction =
        range > 0.0 ? static_cast<float>((CurrentValue - MinValue) / range) : 0.0f;
    if (fraction > 0.0f) {
        painter.FillRoundedRect({track.X, track.Y, track.W * fraction, track.H},
                                track.H * 0.5f, theme.Colors.Primary);
    }
    const Point thumb{CenterX(track, fraction), track.Y + track.H * 0.5f};
    const float thumbRadius = IsHovered() || IsPressed() ? 10.0f : 9.0f;
    painter.FillCircle(thumb, thumbRadius, theme.Colors.Surface);
    painter.FillCircle(thumb, thumbRadius, Color::Transparent());
    painter.StrokeRoundedRect(
        {thumb.X - thumbRadius, thumb.Y - thumbRadius, thumbRadius * 2.0f, thumbRadius * 2.0f},
        thumbRadius, 2.0f, theme.Colors.Primary);
}

bool Slider::OnEvent(const Event& event, UiContext& context) {
    (void)context;
    if (!IsEnabled()) {
        return false;
    }
    if (const auto* button = std::get_if<MouseButtonEvent>(&event)) {
        if (button->Button == 0 && button->Down && Bounds().Contains(button->Position)) {
            SetValue(ValueFromPosition(button->Position.X));
            return true;
        }
        return false;
    }
    if (const auto* pos = std::get_if<MousePositionEvent>(&event)) {
        if (IsPressed()) {
            SetValue(ValueFromPosition(pos->Position.X));
            return true;
        }
        return false;
    }
    if (const auto* wheel = std::get_if<MouseWheelEvent>(&event)) {
        const double step = (MaxValue - MinValue) * 0.05;
        SetValue(CurrentValue + (wheel->DeltaY > 0.0f ? step : -step));
        return Bounds().Contains(wheel->Position);
    }
    if (const auto* key = std::get_if<KeyEvent>(&event)) {
        if (!HasFocus() || key->Action == KeyRelease) {
            return false;
        }
        const double step = (MaxValue - MinValue) * 0.05;
        if (key->Code == Key::Left || key->Code == Key::Down) {
            SetValue(CurrentValue - step);
            return true;
        }
        if (key->Code == Key::Right || key->Code == Key::Up) {
            SetValue(CurrentValue + step);
            return true;
        }
        if (key->Code == Key::Home) {
            SetValue(MinValue);
            return true;
        }
        if (key->Code == Key::End) {
            SetValue(MaxValue);
            return true;
        }
    }
    return false;
}

Size Slider::MeasureContent(float maxWidth, bool constrained) {
    (void)maxWidth;
    (void)constrained;
    const MeasureEnv& env = GetMeasureEnv();
    const float height = env.ThemePtr != nullptr ? env.ThemePtr->Components.Button.HeightMedium : 28.0f;
    return {160.0f, height};
}

AccessibleInfo Slider::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Slider;
    info.Focusable = IsFocusable();
    return info;
}

} // namespace modusui::controls
