#pragma once

#include "../UI/Widget/Widget.hpp"

#include <algorithm>

namespace modusui::controls {

inline float CornerRadiusOf(Painter& painter, const Widget& widget, float fallback) {
    const float radius = widget.GetStyle().CornerRadius;
    return radius > 0.0f ? radius : fallback;
}

inline void PaintBackground(Painter& painter, Widget& widget, Color background) {
    const Style& style = widget.GetStyle();
    const Color bg = style.Background.has_value() ? *style.Background : background;
    const Rect bounds = widget.Bounds();
    if (bounds.IsEmpty()) {
        return;
    }
    const float radius = CornerRadiusOf(painter, widget, painter.Theme().Radius.Small);
    painter.FillRoundedRect(bounds, radius, bg);
    const Color borderColor = style.BorderColor.has_value() ? *style.BorderColor
                                                            : painter.Theme().Colors.Border;
    const float borderWidth = std::max({style.Border.Left, style.Border.Top, style.Border.Right,
                                        style.Border.Bottom});
    if (borderWidth > 0.0f) {
        painter.StrokeRoundedRect(bounds.Inset(borderWidth * 0.5f), radius, borderWidth,
                                  borderColor);
    }
}

inline void PaintBorderOnly(Painter& painter, Widget& widget, Color borderColor, float width) {
    const Rect bounds = widget.Bounds();
    if (bounds.IsEmpty()) {
        return;
    }
    const float radius = CornerRadiusOf(painter, widget, painter.Theme().Radius.Small);
    painter.StrokeRoundedRect(bounds.Inset(width * 0.5f), radius, width, borderColor);
}

inline void PaintFocusRing(Painter& painter, Widget& widget) {
    if (!widget.HasFocus()) {
        return;
    }
    const Rect bounds = widget.Bounds();
    const float radius = CornerRadiusOf(painter, widget, painter.Theme().Radius.Small) + 2.0f;
    painter.StrokeRoundedRect(bounds.Inset(-2.0f), radius, 2.0f, painter.Theme().Colors.Focus);
}

inline float FontSizeOf(Painter& painter, const Widget& widget) {
    const auto& fontSize = widget.GetStyle().FontSize;
    return fontSize.has_value() ? *fontSize : painter.Theme().Typography.Body.Size;
}

inline float FontSizeOfEnv(const Widget& widget) {
    const auto& env = widget.GetMeasureEnv();
    const auto& fontSize = widget.GetStyle().FontSize;
    if (fontSize.has_value()) {
        return *fontSize;
    }
    return env.ThemePtr != nullptr ? env.ThemePtr->Typography.Body.Size : 14.0f;
}

inline Edges PaddingOr(const Widget& widget, const Edges& fallback) {
    const Edges& padding = widget.GetStyle().Padding;
    if (padding.Left > 0.0f || padding.Top > 0.0f || padding.Right > 0.0f || padding.Bottom > 0.0f) {
        return padding;
    }
    return fallback;
}

inline Color Darken(Color color, float amount) {
    return LerpColor(color, Color::Black(), amount);
}

inline Color WithAlpha(Color color, float alpha) {
    color.A *= alpha;
    return color;
}

} // namespace modusui::controls
