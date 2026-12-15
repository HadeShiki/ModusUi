#include "Separator.hpp"

#include "ControlPaint.hpp"

namespace modusui::controls {

void Separator::OnPaint(Painter& painter) {
    const ResolvedStyle resolved =
        ResolveSeparator(painter.Theme(), VisualStatesOf(*this), GetStyle());
    const Rect bounds = Bounds();
    if (bounds.IsEmpty() || resolved.Background.A <= 0.0f) {
        return;
    }
    const Color color = resolved.Background;
    const float width = resolved.BorderWidth > 0.0f ? resolved.BorderWidth : 1.0f;
    if (bounds.W >= bounds.H || bounds.H <= 2.0f) {
        const float y = bounds.Y + bounds.H * 0.5f;
        painter.DrawLine({bounds.X, y}, {bounds.Right(), y}, width, color);
    } else {
        const float x = bounds.X + bounds.W * 0.5f;
        painter.DrawLine({x, bounds.Y}, {x, bounds.Bottom()}, width, color);
    }
}

} // namespace modusui::controls
