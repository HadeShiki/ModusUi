#pragma once

#include "../UI/Widget/Widget.hpp"

#include <cmath>
#include <memory>

namespace modusui::controls {

class ScrollView : public Widget {
public:
    ScrollView() {
        SetName("ScrollView");
        SetClipChildren(true);
        MutableStyle().FlexGrow = 1.0f;
        MutableStyle().FlexShrink = 1.0f;
    }
    const char* ClassName() const override { return "ScrollView"; }

    Widget& SetContent(std::unique_ptr<Widget> content);
    Widget* Content() { return ContentWidget; }
    float OffsetX() const { return OffsetXValue; }
    float OffsetY() const { return OffsetYValue; }
    void SetOffset(float x, float y);
    void SetShowScrollBars(bool show) {
        ShowBars = show;
        MarkDirty(DirtyPaint);
    }

    void OnPaint(Painter& painter) override;
    bool OnEvent(const Event& event, UiContext& context) override;
    void OnAfterLayout() override;
    AccessibleInfo Accessibility() const override;

private:
    void ShiftSubtree(Widget* widget, float dx, float dy);
    void ClampOffset();
    Rect VerticalBarTrack() const;
    Rect VerticalThumb() const;

    Widget* ContentWidget = nullptr;
    float OffsetXValue = 0.0f;
    float OffsetYValue = 0.0f;
    float ContentWidth = 0.0f;
    float ContentHeight = 0.0f;
    bool ShowBars = true;
    bool DraggingBar = false;
    float BarGrabOffset = 0.0f;
};

} // namespace modusui::controls

namespace modusui {
using controls::ScrollView;
}
