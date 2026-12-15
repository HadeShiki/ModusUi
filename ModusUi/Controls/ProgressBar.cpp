#include "ProgressBar.hpp"

#include "ControlPaint.hpp"

namespace modusui::controls {

void ProgressBar::OnPaint(Painter& painter) {
    const Theme& theme = painter.Theme();
    const Rect track = Bounds();
    if (track.IsEmpty()) {
        return;
    }
    painter.FillRoundedRect(track, track.H * 0.5f, theme.Colors.SurfaceVariant);
    if (CurrentValue > 0.0) {
        const Rect fill{track.X, track.Y, track.W * static_cast<float>(CurrentValue), track.H};
        painter.FillGradientRect(fill, theme.Colors.Primary, Darken(theme.Colors.Primary, 0.15f),
                                 Darken(theme.Colors.Primary, 0.25f), theme.Colors.Primary);
        // GradientRect is axis-aligned; clip the rounded ends visually by stroking.
        painter.StrokeRoundedRect(track, track.H * 0.5f, 1.0f, theme.Colors.Border);
    }
}

AccessibleInfo ProgressBar::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::ProgressBar;
    info.Focusable = false;
    return info;
}

} // namespace modusui::controls
