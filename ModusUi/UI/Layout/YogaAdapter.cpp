#include "YogaAdapter.hpp"

#include "../Widget/Widget.hpp"
#include "../../Debug/Stats.hpp"

#include <yoga/Yoga.h>

#include <algorithm>

namespace modusui::ui {
namespace {

YGSize MeasureThunk(YGNodeConstRef node, float width, YGMeasureMode widthMode, float height,
                    YGMeasureMode heightMode) {
    (void)height;
    (void)heightMode;
    auto* widget = static_cast<Widget*>(YGNodeGetContext(node));
    debug::MutableStats().MeasureCalls += 1;
    if (widget == nullptr) {
        return {0.0f, 0.0f};
    }
    const bool constrained = widthMode == YGMeasureModeAtMost || widthMode == YGMeasureModeExactly;
    const float maxWidth = constrained ? width : 0.0f;
    const Size size = widget->MeasureContent(maxWidth, constrained);
    return {size.W, size.H};
}

void ApplyLength(YGNodeRef node, void (*setPx)(YGNodeRef, float),
                 void (*setPercent)(YGNodeRef, float), const Length& length) {
    if (length.IsAuto()) {
        return;
    }
    if (length.Percent) {
        setPercent(node, length.Value);
    } else {
        setPx(node, length.Value);
    }
}

YGJustify MapJustify(JustifyContent value) {
    switch (value) {
        case JustifyContent::FlexStart: return YGJustifyFlexStart;
        case JustifyContent::FlexEnd: return YGJustifyFlexEnd;
        case JustifyContent::Center: return YGJustifyCenter;
        case JustifyContent::SpaceBetween: return YGJustifySpaceBetween;
        case JustifyContent::SpaceAround: return YGJustifySpaceAround;
        case JustifyContent::SpaceEvenly: return YGJustifySpaceEvenly;
    }
    return YGJustifyFlexStart;
}

YGAlign MapAlign(AlignItems value) {
    switch (value) {
        case AlignItems::Auto: return YGAlignAuto;
        case AlignItems::FlexStart: return YGAlignFlexStart;
        case AlignItems::FlexEnd: return YGAlignFlexEnd;
        case AlignItems::Center: return YGAlignCenter;
        case AlignItems::Stretch: return YGAlignStretch;
        case AlignItems::Baseline: return YGAlignBaseline;
    }
    return YGAlignStretch;
}

YGFlexDirection MapDirection(FlexDirection value) {
    switch (value) {
        case FlexDirection::Column: return YGFlexDirectionColumn;
        case FlexDirection::Row: return YGFlexDirectionRow;
        case FlexDirection::ColumnReverse: return YGFlexDirectionColumnReverse;
        case FlexDirection::RowReverse: return YGFlexDirectionRowReverse;
    }
    return YGFlexDirectionColumn;
}

} // namespace

YogaNode::YogaNode() : Node(YGNodeNew()) {}

void YogaNode::SetMeasureEnabled(bool enabled) {
    MeasureEnabledFlag = enabled;
    YGNodeSetMeasureFunc(Node, enabled ? &MeasureThunk : nullptr);
}

YogaNode::~YogaNode() {
    if (Node != nullptr) {
        // Child widgets own their own YogaNodes; detach them first so
        // YGNodeFree does not free nodes still owned by child widgets.
        YGNodeRemoveAllChildren(Node);
        YGNodeFree(Node);
    }
}

YogaNode::YogaNode(YogaNode&& other) noexcept
    : Node(other.Node), MeasureEnabledFlag(other.MeasureEnabledFlag) {
    other.Node = nullptr;
    other.MeasureEnabledFlag = false;
}

YogaNode& YogaNode::operator=(YogaNode&& other) noexcept {
    if (this != &other) {
        if (Node != nullptr) {
            YGNodeFree(Node);
        }
        Node = other.Node;
        MeasureEnabledFlag = other.MeasureEnabledFlag;
        other.Node = nullptr;
        other.MeasureEnabledFlag = false;
    }
    return *this;
}

void YogaNode::SetWidgetContext(Widget* widget) {
    YGNodeSetContext(Node, widget);
}

void YogaNode::Sync(const Style& style, bool visible) {
    YGNodeRef node = Node;
    YGNodeStyleSetDisplay(node, visible ? YGDisplayFlex : YGDisplayNone);
    YGNodeStyleSetFlexDirection(node, MapDirection(style.Direction));
    YGNodeStyleSetJustifyContent(node, MapJustify(style.Justify));
    YGNodeStyleSetAlignItems(node, MapAlign(style.AlignItemsValue));
    YGNodeStyleSetAlignSelf(node, MapAlign(style.AlignSelf));
    YGNodeStyleSetAlignContent(node, MapAlign(style.AlignContent));
    YGNodeStyleSetPositionType(node, style.Position == PositionKind::Absolute
                                         ? YGPositionTypeAbsolute
                                         : YGPositionTypeRelative);
    YGNodeStyleSetFlexWrap(node, style.Wrap ? YGWrapWrap : YGWrapNoWrap);
    YGNodeStyleSetFlexGrow(node, style.FlexGrow);
    YGNodeStyleSetFlexShrink(node, style.FlexShrink);

    ApplyLength(node, YGNodeStyleSetWidth, YGNodeStyleSetWidthPercent, style.Width);
    ApplyLength(node, YGNodeStyleSetHeight, YGNodeStyleSetHeightPercent, style.Height);
    ApplyLength(node, YGNodeStyleSetMinWidth, YGNodeStyleSetMinWidthPercent, style.MinWidth);
    ApplyLength(node, YGNodeStyleSetMinHeight, YGNodeStyleSetMinHeightPercent, style.MinHeight);
    ApplyLength(node, YGNodeStyleSetMaxWidth, YGNodeStyleSetMaxWidthPercent, style.MaxWidth);
    ApplyLength(node, YGNodeStyleSetMaxHeight, YGNodeStyleSetMaxHeightPercent, style.MaxHeight);
    ApplyLength(node, YGNodeStyleSetFlexBasis, YGNodeStyleSetFlexBasisPercent, style.FlexBasis);

    if (style.InsetLeft) YGNodeStyleSetPosition(node, YGEdgeLeft, *style.InsetLeft);
    if (style.InsetTop) YGNodeStyleSetPosition(node, YGEdgeTop, *style.InsetTop);
    if (style.InsetRight) YGNodeStyleSetPosition(node, YGEdgeRight, *style.InsetRight);
    if (style.InsetBottom) YGNodeStyleSetPosition(node, YGEdgeBottom, *style.InsetBottom);

    YGNodeStyleSetMargin(node, YGEdgeLeft, style.Margin.Left);
    YGNodeStyleSetMargin(node, YGEdgeTop, style.Margin.Top);
    YGNodeStyleSetMargin(node, YGEdgeRight, style.Margin.Right);
    YGNodeStyleSetMargin(node, YGEdgeBottom, style.Margin.Bottom);
    YGNodeStyleSetPadding(node, YGEdgeLeft, style.Padding.Left);
    YGNodeStyleSetPadding(node, YGEdgeTop, style.Padding.Top);
    YGNodeStyleSetPadding(node, YGEdgeRight, style.Padding.Right);
    YGNodeStyleSetPadding(node, YGEdgeBottom, style.Padding.Bottom);
    YGNodeStyleSetBorder(node, YGEdgeLeft, style.Border.Left);
    YGNodeStyleSetBorder(node, YGEdgeTop, style.Border.Top);
    YGNodeStyleSetBorder(node, YGEdgeRight, style.Border.Right);
    YGNodeStyleSetBorder(node, YGEdgeBottom, style.Border.Bottom);

    const float rowGap = style.RowGap > 0.0f ? style.RowGap : style.Gap;
    const float columnGap = style.ColumnGap > 0.0f ? style.ColumnGap : style.Gap;
    if (rowGap > 0.0f) {
        YGNodeStyleSetGap(node, YGGutterRow, rowGap);
    }
    if (columnGap > 0.0f) {
        YGNodeStyleSetGap(node, YGGutterColumn, columnGap);
    }
}

void YogaNode::MarkDirty() {
    if (Node != nullptr && MeasureEnabledFlag) {
        YGNodeMarkDirty(Node);
    }
}

void YogaNode::Calculate(float width, float height) {
    debug::MutableStats().LayoutCalls += 1;
    YGNodeCalculateLayout(Node, width, height, YGDirectionLTR);
}

Rect YogaNode::Layout() const {
    if (Node == nullptr) {
        return {};
    }
    return {YGNodeLayoutGetLeft(Node), YGNodeLayoutGetTop(Node), YGNodeLayoutGetWidth(Node),
            YGNodeLayoutGetHeight(Node)};
}

void YogaNode::InsertChild(YogaNode* child, std::size_t index) {
    YGNodeInsertChild(Node, child->Node, static_cast<std::uint32_t>(index));
}

void YogaNode::RemoveChild(YogaNode* child) {
    YGNodeRemoveChild(Node, child->Node);
}

void YogaNode::RemoveAllChildren() {
    YGNodeRemoveAllChildren(Node);
}

std::size_t YogaNode::ChildCount() const {
    return Node != nullptr ? YGNodeGetChildCount(Node) : 0;
}

YGNode* YogaNode::ChildAt(std::size_t index) const {
    return Node != nullptr ? YGNodeGetChild(Node, static_cast<std::uint32_t>(index)) : nullptr;
}

} // namespace modusui::ui
