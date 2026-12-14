#pragma once

#include "../UI/Widget/Widget.hpp"

#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace modusui::controls {

class VirtualListView : public Widget {
public:
    using RowFactory = std::function<std::unique_ptr<Widget>()>;
    using RowBinder = std::function<void(Widget&, int)>;

    VirtualListView() {
        SetName("VirtualListView");
        SetClipChildren(true);
    }
    const char* ClassName() const override { return "VirtualListView"; }

    void SetItemCount(int count) {
        ItemCountValue = std::max(0, count);
        ClampScroll();
        MarkDirty(DirtyLayout | DirtyPaint);
        Yoga().MarkDirty();
    }
    int ItemCount() const { return ItemCountValue; }
    void SetRowHeight(float height) {
        RowHeightValue = std::max(1.0f, height);
        MarkDirty(DirtyLayout | DirtyPaint);
        Yoga().MarkDirty();
    }
    float RowHeight() const { return RowHeightValue; }
    void SetRowFactory(RowFactory factory) { Factory = std::move(factory); }
    void SetRowBinder(RowBinder binder) { Binder = std::move(binder); }
    float ScrollY() const { return ScrollValue; }
    void ScrollTo(float y);
    int InstantiatedRowCount() const { return static_cast<int>(Rows.size()); }

    void OnPaint(Painter& painter) override;
    void PaintChildren(Painter& painter) override;
    bool OnEvent(const Event& event, UiContext& context) override;
    void OnAfterLayout() override;
    Size MeasureContent(float maxWidth, bool constrained) override;
    bool HasMeasure() const override { return true; }
    std::vector<Widget*> HitChildren() override;
    AccessibleInfo Accessibility() const override;

private:
    void EnsureRows();
    void PositionRows();
    void ClampScroll();
    Rect Viewport() const;

    int ItemCountValue = 0;
    float RowHeightValue = 32.0f;
    float ScrollValue = 0.0f;
    RowFactory Factory;
    RowBinder Binder;
    std::map<int, std::unique_ptr<Widget>> Rows;
    std::vector<std::unique_ptr<Widget>> Pool;
};

} // namespace modusui::controls

namespace modusui {
using controls::VirtualListView;
}
