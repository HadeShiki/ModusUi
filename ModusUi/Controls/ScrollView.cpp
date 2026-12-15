#include "ScrollView.hpp"

#include "ControlPaint.hpp"

#include <algorithm>

namespace modusui::controls {

Widget& ScrollView::SetContent(std::unique_ptr<Widget> content) {
    Widget& ref = *content;
    ContentWidget = &ref;
    AddChildWidget(std::move(content));
    return ref;
}

void ScrollView::ClampOffset() {
    const Rect bounds = Bounds();
    const float maxX = std::max(0.0f, ContentWidth - bounds.W);
    const float maxY = std::max(0.0f, ContentHeight - bounds.H);
    OffsetXValue = std::clamp(OffsetXValue, 0.0f, maxX);
    OffsetYValue = std::clamp(OffsetYValue, 0.0f, maxY);
}

void ScrollView::SetOffset(float x, float y) {
    const float beforeX = OffsetXValue;
    const float beforeY = OffsetYValue;
    OffsetXValue = x;
    OffsetYValue = y;
    ClampOffset();
    if (ContentWidget != nullptr) {
        ShiftSubtree(ContentWidget, beforeX - OffsetXValue, beforeY - OffsetYValue);
    }
    MarkDirty(DirtyPaint);
}

void ScrollView::ShiftSubtree(Widget* widget, float dx, float dy) {
    if (widget == nullptr) {
        return;
    }
    const Rect bounds = widget->Bounds();
    widget->SetLayoutBounds({bounds.X + dx, bounds.Y + dy, bounds.W, bounds.H});
    for (Widget* child : widget->ChildWidgets()) {
        ShiftSubtree(child, dx, dy);
    }
}

void ScrollView::OnAfterLayout() {
    if (ContentWidget == nullptr) {
        return;
    }
    ContentWidth = ContentWidget->Bounds().W + OffsetXValue;
    ContentHeight = ContentWidget->Bounds().H + OffsetYValue;
    ClampOffset();
    ShiftSubtree(ContentWidget, -OffsetXValue, -OffsetYValue);
}

Rect ScrollView::VerticalBarTrack() const {
    const Rect bounds = Bounds();
    return {bounds.Right() - 8.0f, bounds.Y + 2.0f, 6.0f, std::max(0.0f, bounds.H - 4.0f)};
}

Rect ScrollView::VerticalThumb() const {
    const Rect track = VerticalBarTrack();
    const Rect bounds = Bounds();
    if (ContentHeight <= bounds.H || bounds.H <= 0.0f || track.H <= 0.0f) {
        return track;
    }
    const float thumbH = track.H * (bounds.H / ContentHeight);
    const float ratio = (ContentHeight - bounds.H) > 0.0f
                            ? OffsetYValue / (ContentHeight - bounds.H)
                            : 0.0f;
    return {track.X, track.Y + (track.H - thumbH) * ratio, track.W, thumbH};
}

void ScrollView::OnPaint(Painter& painter) {
    const Style& style = GetStyle();
    if (style.Background.has_value()) {
        PaintBackground(painter, *this, *style.Background);
    }
    if (!ShowBars || ContentHeight <= Bounds().H) {
        return;
    }
    const Theme& theme = painter.Theme();
    const Rect track = VerticalBarTrack();
    const Rect thumb = VerticalThumb();
    painter.FillRoundedRect(track, 3.0f, WithAlpha(theme.Colors.TextSecondary, 0.25f));
    painter.FillRoundedRect(thumb, 3.0f,
                            DraggingBar ? theme.Colors.Primary : WithAlpha(theme.Colors.TextSecondary, 0.7f));
}

bool ScrollView::OnEvent(const Event& event, UiContext& context) {
    (void)context;
    if (const auto* wheel = std::get_if<MouseWheelEvent>(&event)) {
        if (!Bounds().Contains(wheel->Position)) {
            return false;
        }
        const float beforeX = OffsetXValue;
        const float beforeY = OffsetYValue;
        OffsetYValue -= wheel->DeltaY * 32.0f;
        OffsetXValue -= wheel->DeltaX * 32.0f;
        ClampOffset();
        if (ContentWidget != nullptr) {
            ShiftSubtree(ContentWidget, beforeX - OffsetXValue, beforeY - OffsetYValue);
        }
        MarkDirty(DirtyPaint);
        return true;
    }
    if (const auto* button = std::get_if<MouseButtonEvent>(&event)) {
        const Rect thumb = VerticalThumb();
        const bool onThumb = thumb.Contains(button->Position);
        const bool onTrack = VerticalBarTrack().Contains(button->Position);
        if (button->Down && (onThumb || onTrack)) {
            DraggingBar = true;
            BarGrabOffset = button->Position.Y - thumb.Y;
            if (onTrack && !onThumb) {
                const Rect bounds = Bounds();
                const float ratio = bounds.H > 0.0f
                                        ? (button->Position.Y - bounds.Y) / bounds.H
                                        : 0.0f;
                const float beforeY = OffsetYValue;
                OffsetYValue = ratio * std::max(0.0f, ContentHeight - bounds.H);
                ClampOffset();
                if (ContentWidget != nullptr) {
                    ShiftSubtree(ContentWidget, 0.0f, beforeY - OffsetYValue);
                }
            }
            MarkDirty(DirtyPaint);
            return true;
        }
        if (!button->Down && DraggingBar) {
            DraggingBar = false;
            MarkDirty(DirtyPaint);
            return true;
        }
        return false;
    }
    if (const auto* pos = std::get_if<MousePositionEvent>(&event)) {
        if (DraggingBar) {
            const Rect track = VerticalBarTrack();
            const Rect thumb = VerticalThumb();
            const Rect bounds = Bounds();
            if (track.H > thumb.H && ContentHeight > bounds.H) {
                const float beforeY = OffsetYValue;
                const float ratio =
                    (pos->Position.Y - BarGrabOffset - track.Y) / (track.H - thumb.H);
                OffsetYValue = ratio * (ContentHeight - bounds.H);
                ClampOffset();
                if (ContentWidget != nullptr) {
                    ShiftSubtree(ContentWidget, 0.0f, beforeY - OffsetYValue);
                }
            }
            MarkDirty(DirtyPaint);
            return true;
        }
    }
    return false;
}

AccessibleInfo ScrollView::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Panel;
    return info;
}

} // namespace modusui::controls
