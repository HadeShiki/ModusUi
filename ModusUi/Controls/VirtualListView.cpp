#include "VirtualListView.hpp"

#include "ControlPaint.hpp"
#include "../Debug/Stats.hpp"

#include <algorithm>
#include <cmath>

namespace modusui::controls {

Rect VirtualListView::Viewport() const {
    return ContentBounds();
}

void VirtualListView::ClampScroll() {
    const float maxScroll = std::max(0.0f, ItemCountValue * RowHeightValue - Bounds().H);
    ScrollValue = std::clamp(ScrollValue, 0.0f, maxScroll);
}

void VirtualListView::ScrollTo(float y) {
    ScrollValue = y;
    ClampScroll();
    EnsureRows();
    PositionRows();
    MarkDirty(DirtyPaint);
}

void VirtualListView::EnsureRows() {
    const Rect view = Viewport();
    if (view.H <= 0.0f || RowHeightValue <= 0.0f || Factory == nullptr) {
        return;
    }
    const int buffer = 2;
    int first = static_cast<int>(std::floor(ScrollValue / RowHeightValue)) - buffer;
    int last = static_cast<int>(std::ceil((ScrollValue + view.H) / RowHeightValue)) + buffer;
    first = std::clamp(first, 0, ItemCountValue);
    last = std::clamp(last, 0, ItemCountValue);

    std::vector<int> toRecycle;
    for (const auto& [index, row] : Rows) {
        if (index < first || index >= last) {
            toRecycle.push_back(index);
        }
    }
    for (int index : toRecycle) {
        auto it = Rows.find(index);
        Pool.push_back(std::move(it->second));
        Rows.erase(it);
    }
    for (int index = first; index < last; ++index) {
        if (Rows.contains(index)) {
            continue;
        }
        std::unique_ptr<Widget> row;
        if (!Pool.empty()) {
            row = std::move(Pool.back());
            Pool.pop_back();
        } else {
            row = Factory();
        }
        if (row == nullptr) {
            continue;
        }
        Widget& rowRef = *row;
        Rows.emplace(index, std::move(row));
        if (Binder) {
            Binder(rowRef, index);
        }
    }
    debug::MutableStats().VirtualRowsAlive = static_cast<int>(Rows.size());
}

void VirtualListView::PositionRows() {
    const Rect view = Viewport();
    for (auto& [index, row] : Rows) {
        row->SetLayoutBounds({view.X, view.Y + index * RowHeightValue - ScrollValue, view.W,
                              RowHeightValue});
    }
}

void VirtualListView::OnAfterLayout() {
    ClampScroll();
    EnsureRows();
    PositionRows();
}

void VirtualListView::OnPaint(Painter& painter) {
    const ResolvedStyle resolved =
        ResolvePanel(painter.Theme(), SurfaceKind::Surface, VisualStatesOf(*this), GetStyle());
    PaintResolvedBackground(painter, *this, resolved);
    EnsureRows();
    PositionRows();
}

void VirtualListView::PaintChildren(Painter& painter) {
    const Rect view = Viewport();
    if (view.IsEmpty()) {
        return;
    }
    painter.PushClip(view);
    for (auto& [index, row] : Rows) {
        (void)index;
        row->PaintTree(painter);
    }
    painter.PopClip();
}

bool VirtualListView::OnEvent(const Event& event, UiContext& context) {
    (void)context;
    if (const auto* wheel = std::get_if<MouseWheelEvent>(&event)) {
        if (!Bounds().Contains(wheel->Position)) {
            return false;
        }
        ScrollTo(ScrollValue - wheel->DeltaY * RowHeightValue * 3.0f);
        return true;
    }
    if (const auto* key = std::get_if<KeyEvent>(&event)) {
        if (!HasFocus() || key->Action == KeyRelease) {
            return false;
        }
        if (key->Code == Key::Down) {
            ScrollTo(ScrollValue + RowHeightValue);
            return true;
        }
        if (key->Code == Key::Up) {
            ScrollTo(ScrollValue - RowHeightValue);
            return true;
        }
        if (key->Code == Key::PageDown) {
            ScrollTo(ScrollValue + Bounds().H);
            return true;
        }
        if (key->Code == Key::PageUp) {
            ScrollTo(ScrollValue - Bounds().H);
            return true;
        }
    }
    return false;
}

Size VirtualListView::MeasureContent(float maxWidth, bool constrained) {
    (void)maxWidth;
    (void)constrained;
    const float desired = ItemCountValue * RowHeightValue;
    return {maxWidth > 0.0f ? maxWidth : 240.0f, desired};
}

std::vector<Widget*> VirtualListView::HitChildren() {
    std::vector<Widget*> result;
    for (auto& [index, row] : Rows) {
        (void)index;
        result.push_back(row.get());
    }
    return result;
}

AccessibleInfo VirtualListView::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::List;
    info.Focusable = true;
    return info;
}

} // namespace modusui::controls
