#pragma once

#include "../UI/Widget/Widget.hpp"

namespace modusui::controls {

class Separator : public Widget {
public:
    Separator() { SetName("Separator"); }
    const char* ClassName() const override { return "Separator"; }
    void OnPaint(Painter& painter) override;
};

} // namespace modusui::controls

namespace modusui {
using controls::Separator;
}
