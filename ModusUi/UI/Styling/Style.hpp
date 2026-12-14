#pragma once

#include "../../Core/Object/BasicTypes.hpp"

#include <optional>

namespace modusui {

enum class FlexDirection { Column, Row, ColumnReverse, RowReverse };
enum class JustifyContent { FlexStart, FlexEnd, Center, SpaceBetween, SpaceAround, SpaceEvenly };
enum class AlignItems { Auto, FlexStart, FlexEnd, Center, Stretch, Baseline };
enum class PositionKind { Relative, Absolute };

struct Length {
    float Value = -1.0f;
    bool Percent = false;

    static Length Px(float value) { return {value, false}; }
    static Length PercentOf(float value) { return {value, true}; }
    static Length Auto() { return {}; }
    bool IsAuto() const { return Value < 0.0f; }
    bool operator==(const Length&) const = default;
};

struct Style {
    FlexDirection Direction = FlexDirection::Column;
    JustifyContent Justify = JustifyContent::FlexStart;
    AlignItems AlignItemsValue = AlignItems::Stretch;
    AlignItems AlignSelf = AlignItems::Auto;
    AlignItems AlignContent = AlignItems::Stretch;
    PositionKind Position = PositionKind::Relative;
    bool Wrap = false;

    Length Width;
    Length Height;
    Length MinWidth;
    Length MinHeight;
    Length MaxWidth;
    Length MaxHeight;
    Length FlexBasis;
    float FlexGrow = 0.0f;
    float FlexShrink = 0.0f;

    std::optional<float> InsetLeft;
    std::optional<float> InsetTop;
    std::optional<float> InsetRight;
    std::optional<float> InsetBottom;

    Edges Margin;
    Edges Padding;
    Edges Border;
    float Gap = 0.0f;
    float RowGap = 0.0f;
    float ColumnGap = 0.0f;

    std::optional<Color> Background;
    std::optional<Color> BorderColor;
    float CornerRadius = 0.0f;
    std::optional<Color> TextColor;
    std::optional<float> FontSize;
    float Opacity = 1.0f;

    bool operator==(const Style&) const = default;
};

} // namespace modusui
