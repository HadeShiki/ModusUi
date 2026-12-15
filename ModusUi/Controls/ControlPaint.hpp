#pragma once

#include "../Themes/ComponentResolver.hpp"
#include "../UI/Widget/Widget.hpp"

#include <algorithm>

namespace modusui::controls {

inline float ClampRadius(float radius, const Rect& bounds) {
    return std::min(radius, std::min(bounds.W, bounds.H) * 0.5f);
}

inline void PaintFocusRing(Painter& painter, Widget& widget, const ResolvedStyle& resolved) {
    if (!resolved.DrawFocusRing) {
        return;
    }
    const Rect bounds = widget.Bounds();
    if (bounds.IsEmpty()) {
        return;
    }
    const float radius = ClampRadius(resolved.CornerRadius, bounds) + resolved.FocusRingWidth;
    painter.StrokeRoundedRect(bounds.Inset(-resolved.FocusRingWidth), radius,
                              resolved.FocusRingWidth, resolved.FocusRingColor);
}

inline void PaintResolvedBackground(Painter& painter, Widget& widget, const ResolvedStyle& resolved) {
    const Rect bounds = widget.Bounds();
    if (bounds.IsEmpty()) {
        return;
    }
    const float radius = ClampRadius(resolved.CornerRadius, bounds);
    if (resolved.UseShadow && resolved.Shadow.Alpha > 0.0f) {
        painter.DropShadow(bounds, radius, resolved.Shadow);
    }
    if (resolved.Background.A > 0.0f) {
        painter.FillRoundedRect(bounds, radius, resolved.Background);
    }
    if (resolved.BorderWidth > 0.0f && resolved.BorderColor.A > 0.0f) {
        painter.StrokeRoundedRect(bounds.Inset(resolved.BorderWidth * 0.5f), radius,
                                  resolved.BorderWidth, resolved.BorderColor);
    }
}

inline void PaintResolved(Painter& painter, Widget& widget, const ResolvedStyle& resolved) {
    PaintResolvedBackground(painter, widget, resolved);
    PaintFocusRing(painter, widget, resolved);
}

inline TextStyle ResolveTextStyleFor(Painter& painter, const Widget& widget, TypographyRole role) {
    return ResolveTextStyle(painter.Theme(), role, widget.GetStyle());
}

inline TextStyle ResolveTextStyleForEnv(const Widget& widget, TypographyRole role) {
    const auto& env = widget.GetMeasureEnv();
    TextStyle result = env.ThemePtr != nullptr ? env.ThemePtr->Typography.Role(role)
                                                : TypographyTokens{}.Role(role);
    const auto& fontSize = widget.GetStyle().FontSize;
    if (fontSize.has_value()) {
        result.Size = *fontSize;
    }
    return result;
}

inline rendering::text::FontId FontForStyle(Painter& painter, const TextStyle& style) {
    return ResolveFont(painter.Text(), style);
}

inline rendering::text::FontId FontForStyleEnv(const Widget& widget, const TextStyle& style) {
    const auto& env = widget.GetMeasureEnv();
    if (env.Text != nullptr) {
        rendering::text::FontId font = ResolveFont(*env.Text, style);
        if (font.Valid()) {
            return font;
        }
    }
    return env.Font;
}

inline rendering::text::LayoutParams MakeLayoutParams(Painter& painter, const TextStyle& style,
                                                      float maxWidth, bool wrap,
                                                      rendering::text::TextAlignment alignment =
                                                          rendering::text::TextAlignment::Left) {
    rendering::text::LayoutParams params;
    params.Font = FontForStyle(painter, style);
    params.Size = painter.Scaled(style.Size);
    params.MaxWidth = painter.Scaled(maxWidth);
    params.Alignment = alignment;
    params.LineHeight = style.LineHeight;
    params.LetterSpacing = painter.Scaled(style.LetterSpacing);
    params.Wrap = wrap;
    return params;
}

inline rendering::text::LayoutParams MakeLayoutParamsEnv(
    const Widget& widget, const TextStyle& style, float maxWidth, bool wrap,
    rendering::text::TextAlignment alignment = rendering::text::TextAlignment::Left) {
    const auto& env = widget.GetMeasureEnv();
    const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
    rendering::text::LayoutParams params;
    params.Font = FontForStyleEnv(widget, style);
    params.Size = style.Size * scale;
    params.MaxWidth = maxWidth * scale;
    params.Alignment = alignment;
    params.LineHeight = style.LineHeight;
    params.LetterSpacing = style.LetterSpacing * scale;
    params.Wrap = wrap;
    return params;
}

inline Edges PaddingOr(const Widget& widget, const Edges& fallback) {
    const Edges& padding = widget.GetStyle().Padding;
    if (padding.Left > 0.0f || padding.Top > 0.0f || padding.Right > 0.0f || padding.Bottom > 0.0f) {
        return padding;
    }
    return fallback;
}

inline float CornerRadiusOf(Painter& painter, const Widget& widget, float fallback) {
    (void)painter;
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

inline Color Darken(Color color, float amount) {
    return LerpColor(color, Color::Black(), amount);
}

inline Color WithAlpha(Color color, float alpha) {
    color.A *= alpha;
    return color;
}

} // namespace modusui::controls
