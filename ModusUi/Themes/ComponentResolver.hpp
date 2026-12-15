#pragma once

#include "Theme.hpp"
#include "VisualState.hpp"
#include "../Rendering/Text/TextSystem.hpp"
#include "../UI/Styling/Style.hpp"

#include <string>

namespace modusui {

struct ResolvedStyle {
    Color Background = Color::Transparent();
    Color Foreground = Color::Transparent();
    Color BorderColor = Color::Transparent();
    float BorderWidth = 0.0f;
    float CornerRadius = 0.0f;
    TextStyle Text;
    Edges Padding;
    float MinHeight = 0.0f;
    float Height = 0.0f;
    float Opacity = 1.0f;
    bool DrawFocusRing = false;
    Color FocusRingColor = Color::Transparent();
    float FocusRingWidth = 2.0f;
    ShadowStyle Shadow;
    bool UseShadow = false;
    Color Accent = Color::Transparent();
    Color Fill = Color::Transparent();
    Color FillAlt = Color::Transparent();
    Color SelectionBackground = Color::Transparent();
    Color MutedForeground = Color::Transparent();
    float ChevronSize = 0.0f;
    float BoxSize = 0.0f;
    float Gap = 0.0f;
    float InnerRatio = 0.0f;
    float TrackHeight = 0.0f;
    float ThumbRadius = 0.0f;
    float Stroke = 0.0f;

    bool operator==(const ResolvedStyle&) const = default;
};

Color CompositeOver(Color base, Color overlay);

std::string FontRegistryKey(const std::string& family, FontWeight weight);
rendering::text::FontId ResolveFont(rendering::text::TextSystem& textSystem, const TextStyle& style);
VisualStateSet VisualStatesOf(const ui::Widget& widget);
TextStyle ResolveTextStyle(const Theme& theme, TypographyRole role, const Style& style);

void ApplyStyleOverrides(ResolvedStyle& resolved, const Style& style, const VisualStateSet& states,
                         const Theme& theme);

ResolvedStyle ResolveButton(const Theme& theme, ButtonVariant variant, ComponentSize size,
                            const VisualStateSet& states, const Style& style);
ResolvedStyle ResolveTextField(const Theme& theme, ComponentSize size, const VisualStateSet& states,
                               const Style& style);
ResolvedStyle ResolveCheckBox(const Theme& theme, const VisualStateSet& states, bool checked,
                              const Style& style);
ResolvedStyle ResolveRadio(const Theme& theme, const VisualStateSet& states, bool checked,
                           const Style& style);
ResolvedStyle ResolveSlider(const Theme& theme, const VisualStateSet& states, bool dragging,
                            const Style& style);
ResolvedStyle ResolveScrollBar(const Theme& theme, const VisualStateSet& states, bool dragging,
                               const Style& style);
ResolvedStyle ResolveProgressBar(const Theme& theme, const VisualStateSet& states, const Style& style);
ResolvedStyle ResolveLabel(const Theme& theme, TypographyRole role, const VisualStateSet& states,
                           const Style& style);
ResolvedStyle ResolvePanel(const Theme& theme, SurfaceKind kind, const VisualStateSet& states,
                           const Style& style);
ResolvedStyle ResolveSeparator(const Theme& theme, const VisualStateSet& states, const Style& style);
ResolvedStyle ResolvePopup(const Theme& theme, const VisualStateSet& states, const Style& style);

} // namespace modusui
