#include "ImageView.hpp"

#include "ControlPaint.hpp"

#include <algorithm>

namespace modusui::controls {

void ImageView::OnPaint(Painter& painter) {
    const Rect bounds = ContentBounds();
    if (bounds.IsEmpty() || TextureValue == nullptr) {
        return;
    }
    Rect dest = bounds;
    if (PreserveAspect && TextureValue->Width() > 0 && TextureValue->Height() > 0) {
        const float imageAspect =
            static_cast<float>(TextureValue->Width()) / TextureValue->Height();
        const float boundsAspect = bounds.W / bounds.H;
        if (imageAspect > boundsAspect) {
            const float h = bounds.W / imageAspect;
            dest = {bounds.X, bounds.Y + (bounds.H - h) * 0.5f, bounds.W, h};
        } else {
            const float w = bounds.H * imageAspect;
            dest = {bounds.X + (bounds.W - w) * 0.5f, bounds.Y, w, bounds.H};
        }
    }
    painter.PushClip(bounds);
    painter.DrawImage(TextureValue, dest);
    painter.PopClip();
}

AccessibleInfo ImageView::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Image;
    info.Focusable = false;
    return info;
}

} // namespace modusui::controls
