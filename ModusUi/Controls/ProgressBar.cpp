#include "ProgressBar.hpp"

#include "ControlPaint.hpp"

#include <algorithm>

namespace modusui::controls {

void ProgressBar::OnPaint(Painter& painter) {
    const ResolvedStyle resolved =
        ResolveProgressBar(painter.Theme(), VisualStatesOf(*this), GetStyle());
    const Rect bounds = Bounds();
    if (bounds.IsEmpty()) {
        return;
    }
    const float trackHeight = std::min(resolved.TrackHeight, bounds.H);
    const Rect track{bounds.X, bounds.Y + (bounds.H - trackHeight) * 0.5f, bounds.W, trackHeight};
    const float radius = track.H * 0.5f;
    painter.FillRoundedRect(track, radius, resolved.Background);
    if (CurrentValue > 0.0) {
        const Rect fill{track.X, track.Y, track.W * static_cast<float>(CurrentValue), track.H};
        painter.FillGradientRect(fill, resolved.Fill, resolved.FillAlt, resolved.FillAlt,
                                 resolved.Fill);
    }
}

Size ProgressBar::MeasureContent(float maxWidth, bool constrained) {
    (void)maxWidth;
    (void)constrained;
    const auto& env = GetMeasureEnv();
    Theme fallback;
    const Theme& theme = env.ThemePtr != nullptr ? *env.ThemePtr : fallback;
    const ResolvedStyle resolved =
        ResolveProgressBar(theme, VisualStatesOf(*this), GetStyle());
    const float textHeight = resolved.Text.Size * resolved.Text.LineHeight;
    return {160.0f, std::max(resolved.MinHeight, textHeight)};
}

AccessibleInfo ProgressBar::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::ProgressBar;
    info.Focusable = false;
    return info;
}

} // namespace modusui::controls
