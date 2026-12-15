#pragma once

#include "../UI/Widget/Widget.hpp"

namespace modusui::controls {

class Panel : public Widget {
public:
    Panel() { SetName("Panel"); }
    const char* ClassName() const override { return "Panel"; }
    void SetSurfaceKind(SurfaceKind kind) {
        KindValue = kind;
        MarkDirty(DirtyPaint);
    }
    SurfaceKind SurfaceKindValue() const { return KindValue; }
    void OnPaint(Painter& painter) override;
    AccessibleInfo Accessibility() const override;

private:
    SurfaceKind KindValue = SurfaceKind::Surface;
};

} // namespace modusui::controls

namespace modusui {
using controls::Panel;
}
