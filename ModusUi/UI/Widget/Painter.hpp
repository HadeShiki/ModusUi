#pragma once

#include "../../Core/Object/BasicTypes.hpp"
#include "../../Rendering/Compositor/Compositor.hpp"
#include "../../Rendering/RHI/Rhi.hpp"
#include "../../Rendering/Text/TextSystem.hpp"
#include "../../Themes/Theme.hpp"

#include <memory>
#include <string>
#include <string_view>

namespace modusui::ui {

class Painter {
public:
    Painter(rendering::Compositor& compositor, rendering::text::TextSystem& textSystem,
            const modusui::Theme& theme, float scale, double timeSeconds)
        : CompositorRef(compositor), TextRef(textSystem), ThemeRef(theme), ScaleValue(scale),
          TimeValue(timeSeconds) {}

    rendering::Compositor& Compositor() { return CompositorRef; }
    rendering::text::TextSystem& Text() { return TextRef; }
    const Theme& Theme() const { return ThemeRef; }
    float Scale() const { return ScaleValue; }
    double TimeSeconds() const { return TimeValue; }
    float Scaled(float logical) const { return logical * ScaleValue; }

    void FillRect(Rect rect, Color color) { CompositorRef.FillRect(rect, color); }
    void FillRoundedRect(Rect rect, float radius, Color color) {
        CompositorRef.FillRoundedRect(rect, radius, color);
    }
    void StrokeRoundedRect(Rect rect, float radius, float width, Color color) {
        CompositorRef.StrokeRoundedRect(rect, radius, width, color);
    }
    void BorderRect(Rect rect, float radius, Color color, float width = 1.0f) {
        StrokeRoundedRect(rect, radius, width, color);
    }
    void FillCircle(Point center, float radius, Color color) {
        CompositorRef.FillCircle(center, radius, color);
    }
    void DrawLine(Point from, Point to, float width, Color color) {
        CompositorRef.StrokeLine(from, to, width, color);
    }
    void FillGradientRect(Rect rect, Color topLeft, Color topRight, Color bottomRight,
                          Color bottomLeft) {
        CompositorRef.FillGradientRect(rect, topLeft, topRight, bottomRight, bottomLeft);
    }
    void FillRoundedGradientRect(Rect rect, float radius, Color left, Color right) {
        CompositorRef.FillRoundedGradientRect(rect, radius, left, right);
    }
    void DrawImage(rendering::rhi::RhiTexture* texture, Rect dest, Color tint = Color::White()) {
        CompositorRef.DrawImage(texture, dest, tint);
    }
    void DrawImageUv(rendering::rhi::RhiTexture* texture, Rect dest, UvRect uv,
                     Color tint = Color::White()) {
        CompositorRef.DrawImage(texture, dest, uv, tint);
    }
    void PushClip(Rect rect) { CompositorRef.PushScissor(rect); }
    void PopClip() { CompositorRef.PopScissor(); }

    void DropShadow(Rect rect, float radius, const ShadowStyle& shadow) {
        if (shadow.Alpha <= 0.0f) {
            return;
        }
        for (int i = 3; i >= 1; --i) {
            const float t = static_cast<float>(i) / 3.0f;
            const float spread = shadow.Spread * t;
            Color layer = {0.0f, 0.0f, 0.0f, shadow.Alpha * t * 0.4f};
            CompositorRef.FillRoundedRect(
                {rect.X - spread * 0.5f, rect.Y + shadow.OffsetY * t, rect.W + spread,
                 rect.H + spread},
                radius + spread * 0.5f, layer);
        }
    }

    void DropShadow(Rect rect, float radius, Color color) {
        for (int i = 3; i >= 1; --i) {
            Color layer = color;
            layer.A *= 0.22f / static_cast<float>(i);
            const float spread = static_cast<float>(i) * 2.0f;
            CompositorRef.FillRoundedRect(
                {rect.X - spread * 0.5f, rect.Y + spread * 0.5f - 1.0f,
                 rect.W + spread, rect.H + spread},
                radius + spread * 0.5f, layer);
        }
    }

    std::shared_ptr<const rendering::text::TextLayout> LayoutText(
        std::string_view text, rendering::text::FontId font, float fontSize, float maxWidth = 0.0f,
        rendering::text::TextAlignment alignment = rendering::text::TextAlignment::Left,
        bool wrap = true) {
        rendering::text::LayoutParams params;
        params.Font = font;
        params.Size = Scaled(fontSize);
        params.MaxWidth = Scaled(maxWidth);
        params.Alignment = alignment;
        params.Wrap = wrap;
        return TextRef.Layout(text, params);
    }

    std::shared_ptr<const rendering::text::TextLayout> LayoutText(
        std::string_view text, const TextStyle& style, rendering::text::FontId font,
        float maxWidth = 0.0f,
        rendering::text::TextAlignment alignment = rendering::text::TextAlignment::Left,
        bool wrap = true) {
        rendering::text::LayoutParams params;
        params.Font = font;
        params.Size = Scaled(style.Size);
        params.MaxWidth = Scaled(maxWidth);
        params.Alignment = alignment;
        params.LineHeight = style.LineHeight;
        params.Wrap = wrap;
        params.LetterSpacing = Scaled(style.LetterSpacing);
        return TextRef.Layout(text, params);
    }

    void DrawTextLayout(const rendering::text::TextLayout& layout, Point origin, Color color) {
        for (const auto& line : layout.Lines) {
            for (const auto& glyph : line.Glyphs) {
                rendering::rhi::RhiTexture* texture = TextRef.GpuTexture(glyph.AtlasPage);
                if (texture == nullptr) {
                    continue;
                }
                Rect dest{origin.X + glyph.Bounds.X / ScaleValue,
                          origin.Y + glyph.Bounds.Y / ScaleValue,
                          glyph.Bounds.W / ScaleValue, glyph.Bounds.H / ScaleValue};
                CompositorRef.DrawGlyphQuad(texture, dest, glyph.Uv, color);
            }
        }
    }

    void DrawText(std::string_view text, Rect bounds, const TextStyle& style,
                  rendering::text::FontId font, Color color,
                  rendering::text::TextAlignment alignment = rendering::text::TextAlignment::Left,
                  bool wrap = true) {
        auto layout = LayoutText(text, style, font, bounds.W, alignment, wrap);
        DrawTextLayout(*layout, {bounds.X, bounds.Y}, color);
    }

    void DrawText(std::string_view text, Rect bounds, rendering::text::FontId font, float fontSize,
                  Color color, rendering::text::TextAlignment alignment =
                                   rendering::text::TextAlignment::Left,
                  bool wrap = true) {
        auto layout = LayoutText(text, font, fontSize, bounds.W, alignment, wrap);
        DrawTextLayout(*layout, {bounds.X, bounds.Y}, color);
    }

private:
    rendering::Compositor& CompositorRef;
    rendering::text::TextSystem& TextRef;
    const modusui::Theme& ThemeRef;
    float ScaleValue;
    double TimeValue;
};

} // namespace modusui::ui
