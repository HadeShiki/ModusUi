#include "Panel.hpp"

#include "ControlPaint.hpp"

namespace modusui::controls {

void Panel::OnPaint(Painter& painter) {
    Widget::OnPaint(painter);
    const Style& style = GetStyle();
    if (!style.Background.has_value() && style.BorderColor.has_value() == false) {
        const float borderWidth = std::max({style.Border.Left, style.Border.Top, style.Border.Right,
                                            style.Border.Bottom});
        if (borderWidth <= 0.0f) {
            return;
        }
    }
    PaintBackground(painter, *this, painter.Theme().Colors.Surface);
}

AccessibleInfo Panel::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Panel;
    return info;
}

} // namespace modusui::controls
