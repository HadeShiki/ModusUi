#include "Slider.hpp"

#include "ControlPaint.hpp"

#include <algorithm>

namespace modusui::controls {
namespace {

ResolvedStyle SliderResolvedFor(const Slider& slider) {
    const auto& env = slider.GetMeasureEnv();
    Theme fallback;
    const Theme& theme = env.ThemePtr != nullptr ? *env.ThemePtr : fallback;
    return ResolveSlider(theme, VisualStatesOf(slider), slider.IsPressed(), slider.GetStyle());
}

float CenterX(const Rect& track, float fraction) {
    return track.X + track.W * fraction;
}
} // namespace

Rect Slider::TrackRect() const {
    const ResolvedStyle resolved = SliderResolvedFor(*this);
    const Rect bounds = Bounds();
    const float inset = resolved.ThumbRadius + 2.0f;
    return {bounds.X + inset, bounds.Y + (bounds.H - resolved.TrackHeight) * 0.5f,
            std::max(0.0f, bounds.W - inset * 2.0f), resolved.TrackHeight};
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
    const ResolvedStyle resolved =
        ResolveSlider(painter.Theme(), VisualStatesOf(*this), IsPressed(), GetStyle());
    PaintFocusRing(painter, *this, resolved);
    const Rect track = TrackRect();
    painter.FillRoundedRect(track, track.H * 0.5f, resolved.Background);
    const double range = MaxValue - MinValue;
    const float fraction =
        range > 0.0 ? static_cast<float>((CurrentValue - MinValue) / range) : 0.0f;
    if (fraction > 0.0f) {
        painter.FillRoundedRect({track.X, track.Y, track.W * fraction, track.H}, track.H * 0.5f,
                                resolved.Fill);
    }
    const Point thumb{CenterX(track, fraction), track.Y + track.H * 0.5f};
    const float thumbRadius =
        resolved.ThumbRadius + (IsHovered() || IsPressed() ? 1.0f : 0.0f);
    painter.FillCircle(thumb, thumbRadius, resolved.Foreground);
    painter.StrokeRoundedRect(
        {thumb.X - thumbRadius, thumb.Y - thumbRadius, thumbRadius * 2.0f, thumbRadius * 2.0f},
        thumbRadius, resolved.BorderWidth, resolved.BorderColor);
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
    const ResolvedStyle resolved = SliderResolvedFor(*this);
    return {160.0f, resolved.MinHeight > 0.0f ? resolved.MinHeight : 28.0f};
}

AccessibleInfo Slider::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Slider;
    info.Focusable = IsFocusable();
    return info;
}

} // namespace modusui::controls
