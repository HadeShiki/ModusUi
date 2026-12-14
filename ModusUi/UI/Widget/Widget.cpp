#include "Widget.hpp"

#include "../../Debug/Stats.hpp"

#include <cmath>

namespace modusui::ui {

Widget::Widget() {
    YogaValue.SetWidgetContext(this);
}

Widget& Widget::AddChildWidget(std::unique_ptr<Widget> child) {
    Widget& ref = *child;
    ref.SetParentInternal(this);
    MutableChildren().push_back(std::move(child));
    MarkDirty(DirtyChildren | DirtyLayout | DirtyPaint);
    return ref;
}

Widget& Widget::InsertChildWidgetAt(std::unique_ptr<Widget> child, std::size_t index) {
    Widget& ref = *child;
    ref.SetParentInternal(this);
    auto& children = MutableChildren();
    const std::size_t clamped = std::min(index, children.size());
    children.insert(children.begin() + static_cast<std::ptrdiff_t>(clamped), std::move(child));
    MarkDirty(DirtyChildren | DirtyLayout | DirtyPaint);
    return ref;
}

bool Widget::RemoveChildWidget(Widget* child) {
    auto& children = MutableChildren();
    for (auto it = children.begin(); it != children.end(); ++it) {
        if (it->get() == child) {
            children.erase(it);
            MarkDirty(DirtyChildren | DirtyLayout | DirtyPaint);
            return true;
        }
    }
    return false;
}

void Widget::SetLayoutBounds(Rect bounds) {
    const float eps = 0.01f;
    if (std::abs(bounds.X - BoundsValue.X) > eps || std::abs(bounds.Y - BoundsValue.Y) > eps ||
        std::abs(bounds.W - BoundsValue.W) > eps || std::abs(bounds.H - BoundsValue.H) > eps) {
        BoundsValue = bounds;
        MarkDirty(DirtyPaint);
    } else {
        BoundsValue = bounds;
    }
}

Rect Widget::ContentBounds() const {
    const Edges& padding = StyleValue.Padding;
    const Edges& border = StyleValue.Border;
    return {BoundsValue.X + padding.Left + border.Left, BoundsValue.Y + padding.Top + border.Top,
            std::max(0.0f, BoundsValue.W - padding.Horizontal() - border.Horizontal()),
            std::max(0.0f, BoundsValue.H - padding.Vertical() - border.Vertical())};
}

void Widget::SyncToYoga() {
    YogaValue.Sync(StyleValue, IsVisible());
    std::size_t widgetChildCount = 0;
    for (auto& child : MutableChildren()) {
        if (AsWidget(child.get()) != nullptr) {
            ++widgetChildCount;
        }
    }
    if (widgetChildCount > 0) {
        YogaValue.SetMeasureEnabled(false);
    }
    if (IsDirty(DirtyChildren)) {
        YogaValue.RemoveAllChildren();
        std::size_t index = 0;
        for (auto& child : MutableChildren()) {
            if (auto* widgetChild = AsWidget(child.get())) {
                YogaValue.InsertChild(&widgetChild->Yoga(), index);
                ++index;
            }
        }
        YogaValue.MarkDirty();
    }
    YogaValue.SetMeasureEnabled(widgetChildCount == 0 && HasMeasure());
}

void Widget::SetHovered(bool hovered) {
    if (HoveredFlag == hovered) {
        return;
    }
    HoveredFlag = hovered;
    MarkDirty(DirtyPaint);
}

void Widget::SetPressed(bool pressed) {
    if (PressedFlag == pressed) {
        return;
    }
    PressedFlag = pressed;
    MarkDirty(DirtyPaint);
}

void Widget::OnPaint(Painter& painter) {
    if (PaintCallbackValue) {
        PaintCallbackValue(painter, *this);
    }
}

void Widget::PaintChildren(Painter& painter) {
    for (auto& child : MutableChildren()) {
        if (auto* widgetChild = AsWidget(child.get())) {
            widgetChild->PaintTree(painter);
        }
    }
}

void Widget::PaintTree(Painter& painter) {
    if (!IsVisible()) {
        return;
    }
    debug::MutableStats().PaintedWidgets += 1;
    OnPaint(painter);
    if (ClipChildrenFlag) {
        painter.PushClip(BoundsValue);
        PaintChildren(painter);
        painter.PopClip();
    } else {
        PaintChildren(painter);
    }
}

bool Widget::OnEvent(const Event&, UiContext&) {
    return false;
}

bool Widget::OnCaptureEvent(const Event&, UiContext&) {
    return false;
}

void Widget::OnFocusChanged(bool) {}

Size Widget::MeasureContent(float, bool) {
    return {};
}

AccessibleInfo Widget::Accessibility() const {
    AccessibleInfo info;
    info.Role = AccessibleRole::Panel;
    info.Label = Name();
    info.Focusable = IsFocusable();
    info.Enabled = IsEnabled();
    return info;
}

std::vector<Widget*> Widget::ChildWidgets() {
    std::vector<Widget*> result;
    for (auto& child : MutableChildren()) {
        if (auto* widgetChild = AsWidget(child.get())) {
            result.push_back(widgetChild);
        }
    }
    return result;
}

std::vector<Widget*> Widget::HitChildren() {
    return ChildWidgets();
}

Widget* AsWidget(Object* object) {
    return object != nullptr ? dynamic_cast<Widget*>(object) : nullptr;
}

const Widget* AsWidget(const Object* object) {
    return object != nullptr ? dynamic_cast<const Widget*>(object) : nullptr;
}

} // namespace modusui::ui
