#include "Panel.hpp"

#include "ControlPaint.hpp"

namespace modusui::controls {

void Panel::OnPaint(Painter& painter) {
    Widget::OnPaint(painter);
    const ResolvedStyle resolved =
        ResolvePanel(painter.Theme(), KindValue, VisualStatesOf(*this), GetStyle());
    PaintResolvedBackground(painter, *this, resolved);
}

AccessibleInfo Panel::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Panel;
    return info;
}

} // namespace modusui::controls
