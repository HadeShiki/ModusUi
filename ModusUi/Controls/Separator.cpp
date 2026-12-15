#include "Separator.hpp"

namespace modusui::controls {

void Separator::OnPaint(Painter& painter) {
    const Rect bounds = Bounds();
    if (bounds.IsEmpty()) {
        return;
    }
    const Color color = painter.Theme().Colors.Border;
    if (bounds.W >= bounds.H || bounds.H <= 2.0f) {
        const float y = bounds.Y + bounds.H * 0.5f;
        painter.DrawLine({bounds.X, y}, {bounds.Right(), y}, 1.0f, color);
    } else {
        const float x = bounds.X + bounds.W * 0.5f;
        painter.DrawLine({x, bounds.Y}, {x, bounds.Bottom()}, 1.0f, color);
    }
}

} // namespace modusui::controls
