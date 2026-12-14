#pragma once

#include "../../Core/Object/BasicTypes.hpp"
#include "../../UI/Widget/Painter.hpp"

namespace modusui::rendering::effects {

inline void DropShadow(ui::Painter& painter, Rect rect, float radius, Color color) {
    painter.DropShadow(rect, radius, color);
}

} // namespace modusui::rendering::effects
