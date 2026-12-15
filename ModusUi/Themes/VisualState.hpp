#pragma once

#include "../UI/Widget/Widget.hpp"

#include <cstdint>

namespace modusui {

struct VisualStateSet {
    bool Hovered = false;
    bool Pressed = false;
    bool Focused = false;
    bool Disabled = false;
    bool Selected = false;

    bool operator==(const VisualStateSet&) const = default;

    static VisualStateSet FromWidget(const ui::Widget& widget) {
        VisualStateSet states;
        states.Hovered = widget.IsHovered();
        states.Pressed = widget.IsPressed();
        states.Focused = widget.HasFocus();
        states.Disabled = !widget.IsEnabled();
        states.Selected = false;
        return states;
    }
};

} // namespace modusui
