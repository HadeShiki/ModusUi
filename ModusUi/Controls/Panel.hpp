#pragma once

#include "../UI/Widget/Widget.hpp"

namespace modusui::controls {

class Panel : public Widget {
public:
    Panel() { SetName("Panel"); }
    const char* ClassName() const override { return "Panel"; }
    void OnPaint(Painter& painter) override;
    AccessibleInfo Accessibility() const override;
};

} // namespace modusui::controls

namespace modusui {
using controls::Panel;
}
