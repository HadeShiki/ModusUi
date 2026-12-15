#include "ComponentResolver.hpp"

#include <algorithm>

namespace modusui {

Color CompositeOver(Color base, Color overlay) {
    const float outA = overlay.A + base.A * (1.0f - overlay.A);
    if (outA <= 0.0f) {
        return Color::Transparent();
    }
    Color result;
    result.R = (overlay.R * overlay.A + base.R * base.A * (1.0f - overlay.A)) / outA;
    result.G = (overlay.G * overlay.A + base.G * base.A * (1.0f - overlay.A)) / outA;
    result.B = (overlay.B * overlay.A + base.B * base.A * (1.0f - overlay.A)) / outA;
    result.A = outA;
    return result;
}

std::string FontRegistryKey(const std::string& family, FontWeight weight) {
    const char* weightName = "Regular";
    if (weight == FontWeight::Medium) {
        weightName = "Medium";
    } else if (weight == FontWeight::Bold) {
        weightName = "Bold";
    }
    return family + "#" + weightName;
}

rendering::text::FontId ResolveFont(rendering::text::TextSystem& textSystem, const TextStyle& style) {
    return textSystem.FindFont(FontRegistryKey(style.Family, style.Weight));
}

VisualStateSet VisualStatesOf(const ui::Widget& widget) {
    return VisualStateSet::FromWidget(widget);
}

namespace {

VisualStateSet WithoutPointerStates(const VisualStateSet& states) {
    VisualStateSet result = states;
    result.Hovered = false;
    result.Pressed = false;
    return result;
}

} // namespace

TextStyle ResolveTextStyle(const Theme& theme, TypographyRole role, const Style& style) {
    TextStyle result = theme.Typography.Role(role);
    if (style.FontSize.has_value()) {
        result.Size = *style.FontSize;
    }
    return result;
}

void ApplyStyleOverrides(ResolvedStyle& resolved, const Style& style, const VisualStateSet& states,
                         const Theme& theme) {
    if (style.Background.has_value()) {
        resolved.Background = *style.Background;
    }

    if (states.Disabled) {
        if (!style.Background.has_value()) {
            resolved.Background = theme.Colors.DisabledContainer;
        }
    } else {
        if (states.Selected) {
            resolved.Background = CompositeOver(resolved.Background, theme.Colors.SelectedOverlay);
        }
        if (states.Hovered) {
            resolved.Background = CompositeOver(resolved.Background, theme.Colors.HoverOverlay);
        }
        if (states.Pressed) {
            resolved.Background = CompositeOver(resolved.Background, theme.Colors.PressedOverlay);
        }
    }

    if (style.TextColor.has_value()) {
        resolved.Foreground = *style.TextColor;
    } else if (states.Disabled) {
        resolved.Foreground = theme.Colors.DisabledContent;
    }

    if (style.BorderColor.has_value()) {
        resolved.BorderColor = *style.BorderColor;
    }
    if (style.CornerRadius > 0.0f) {
        resolved.CornerRadius = style.CornerRadius;
    }
    if (style.FontSize.has_value()) {
        resolved.Text.Size = *style.FontSize;
    }

    resolved.DrawFocusRing = states.Focused && !states.Disabled;
    resolved.FocusRingColor = theme.Colors.Focus;
    resolved.FocusRingWidth = theme.Borders.FocusWidth;

    resolved.Opacity = style.Opacity;
    if (resolved.Opacity != 1.0f) {
        resolved.Background.A *= resolved.Opacity;
        resolved.Foreground.A *= resolved.Opacity;
        resolved.BorderColor.A *= resolved.Opacity;
        resolved.Accent.A *= resolved.Opacity;
        resolved.Fill.A *= resolved.Opacity;
        resolved.FillAlt.A *= resolved.Opacity;
    }
}

ResolvedStyle ResolveButton(const Theme& theme, ButtonVariant variant, ComponentSize size,
                            const VisualStateSet& states, const Style& style) {
    ResolvedStyle resolved;
    switch (variant) {
        case ButtonVariant::Primary:
            resolved.Background = theme.Colors.Primary;
            resolved.Foreground = theme.Colors.OnPrimary;
            resolved.BorderColor = theme.Colors.Primary;
            resolved.BorderWidth = 0.0f;
            resolved.Accent = theme.Colors.Primary;
            break;
        case ButtonVariant::Secondary:
            resolved.Background = theme.Colors.SurfaceVariant;
            resolved.Foreground = theme.Colors.TextPrimary;
            resolved.BorderColor = theme.Colors.Border;
            resolved.BorderWidth = theme.Borders.Width;
            resolved.Accent = theme.Colors.SurfaceVariant;
            break;
        case ButtonVariant::Ghost:
            resolved.Background = Color::Transparent();
            resolved.Foreground = theme.Colors.TextPrimary;
            resolved.BorderColor = Color::Transparent();
            resolved.BorderWidth = 0.0f;
            resolved.Accent = Color::Transparent();
            break;
        case ButtonVariant::Outline:
            resolved.Background = Color::Transparent();
            resolved.Foreground = theme.Colors.Primary;
            resolved.BorderColor = theme.Colors.Primary;
            resolved.BorderWidth = theme.Borders.Width;
            resolved.Accent = theme.Colors.Primary;
            break;
        case ButtonVariant::Danger:
            resolved.Background = theme.Colors.Danger;
            resolved.Foreground = theme.Colors.OnDanger;
            resolved.BorderColor = theme.Colors.Danger;
            resolved.BorderWidth = 0.0f;
            resolved.Accent = theme.Colors.Danger;
            break;
    }
    resolved.CornerRadius = theme.Radius.Medium;
    resolved.Text = ResolveTextStyle(theme, TypographyRole::Button, style);
    resolved.Padding = theme.Components.Button.Padding(size);
    resolved.MinHeight = theme.Components.Button.Height(size);
    resolved.Height = resolved.MinHeight;
    ApplyStyleOverrides(resolved, style, states, theme);
    return resolved;
}

ResolvedStyle ResolveTextField(const Theme& theme, ComponentSize size, const VisualStateSet& states,
                               const Style& style) {
    ResolvedStyle resolved;
    resolved.Background = theme.Colors.Surface;
    resolved.Foreground = theme.Colors.TextPrimary;
    resolved.BorderColor = theme.Colors.Border;
    resolved.BorderWidth = theme.Borders.Width;
    resolved.CornerRadius = theme.Radius.Small;
    resolved.Text = ResolveTextStyle(theme, TypographyRole::Body, style);
    resolved.Padding = theme.Components.TextField.Padding(size);
    resolved.MinHeight = theme.Components.TextField.Height(size);
    resolved.Height = resolved.MinHeight;
    resolved.Accent = theme.Colors.Primary;
    resolved.SelectionBackground = WithAlphaValue(theme.Colors.Primary, 0.35f);
    resolved.ChevronSize = theme.Components.ComboBox.ChevronSize;
    resolved.Stroke = theme.Borders.StrongWidth;
    ApplyStyleOverrides(resolved, style, states, theme);
    resolved.MutedForeground =
        states.Disabled ? theme.Colors.DisabledContent : theme.Colors.TextSecondary;
    resolved.MutedForeground.A *= style.Opacity;
    return resolved;
}

ResolvedStyle ResolveCheckBox(const Theme& theme, const VisualStateSet& states, bool checked,
                              const Style& style) {
    ResolvedStyle resolved;
    resolved.Background = checked ? theme.Colors.Primary : theme.Colors.Surface;
    resolved.Foreground = theme.Colors.TextPrimary;
    resolved.BorderColor = checked ? theme.Colors.Primary : theme.Colors.BorderStrong;
    resolved.BorderWidth = theme.Components.CheckBox.BorderWidth;
    resolved.CornerRadius = theme.Components.CheckBox.CornerRadius;
    resolved.Text = ResolveTextStyle(theme, TypographyRole::Body, style);
    resolved.BoxSize = theme.Components.CheckBox.BoxSize;
    resolved.Gap = theme.Components.CheckBox.Gap;
    resolved.Stroke = theme.Components.CheckBox.CheckStroke;
    resolved.Accent = checked ? theme.Colors.OnPrimary : Color::Transparent();
    resolved.Fill = resolved.Background;
    ApplyStyleOverrides(resolved, style, states, theme);
    if (states.Disabled && checked) {
        resolved.Accent = theme.Colors.DisabledContent;
        resolved.Fill = theme.Colors.DisabledContainer;
        if (!style.Background.has_value()) {
            resolved.Background = theme.Colors.DisabledContainer;
        }
    } else {
        resolved.Fill = checked ? theme.Colors.Primary : theme.Colors.Surface;
        if (style.Background.has_value()) {
            resolved.Fill = resolved.Background;
        }
    }
    return resolved;
}

ResolvedStyle ResolveRadio(const Theme& theme, const VisualStateSet& states, bool checked,
                           const Style& style) {
    ResolvedStyle resolved;
    resolved.Background = theme.Colors.Surface;
    resolved.Foreground = theme.Colors.TextPrimary;
    resolved.BorderColor = checked ? theme.Colors.Primary : theme.Colors.BorderStrong;
    resolved.BorderWidth = theme.Components.Radio.Stroke;
    resolved.CornerRadius = theme.Radius.Full;
    resolved.Text = ResolveTextStyle(theme, TypographyRole::Body, style);
    resolved.BoxSize = theme.Components.Radio.Diameter;
    resolved.Gap = theme.Components.Radio.Gap;
    resolved.InnerRatio = theme.Components.Radio.InnerRatio;
    resolved.Stroke = theme.Components.Radio.Stroke;
    resolved.Accent = checked ? theme.Colors.Primary : Color::Transparent();
    if (states.Disabled) {
        resolved.Accent = checked ? theme.Colors.DisabledContent : Color::Transparent();
    }
    ApplyStyleOverrides(resolved, style, states, theme);
    if (states.Disabled) {
        resolved.Accent = checked ? theme.Colors.DisabledContent : Color::Transparent();
    }
    return resolved;
}

ResolvedStyle ResolveSlider(const Theme& theme, const VisualStateSet& states, bool dragging,
                            const Style& style) {
    (void)dragging;
    ResolvedStyle resolved;
    resolved.Background = theme.Colors.SurfaceVariant;
    resolved.Foreground = theme.Colors.Surface;
    resolved.BorderColor = theme.Colors.Primary;
    resolved.BorderWidth = theme.Components.Slider.ThumbStroke;
    resolved.CornerRadius = theme.Radius.Full;
    resolved.Text = ResolveTextStyle(theme, TypographyRole::Body, style);
    resolved.TrackHeight = theme.Components.Slider.TrackHeight;
    resolved.ThumbRadius = theme.Components.Slider.ThumbRadius;
    resolved.MinHeight = theme.Components.Slider.ThumbRadius * 2.0f + 4.0f;
    resolved.Height = resolved.MinHeight;
    resolved.Accent = theme.Colors.Primary;
    resolved.Fill = theme.Colors.Primary;
    if (states.Disabled) {
        resolved.Accent = theme.Colors.DisabledContent;
        resolved.Fill = theme.Colors.DisabledContent;
        resolved.BorderColor = theme.Colors.DisabledContent;
        resolved.Foreground = theme.Colors.DisabledContainer;
    }
    ApplyStyleOverrides(resolved, style, states, theme);
    if (states.Disabled && !style.TextColor.has_value()) {
        resolved.Foreground = theme.Colors.DisabledContainer;
    }
    return resolved;
}

ResolvedStyle ResolveScrollBar(const Theme& theme, const VisualStateSet& states, bool dragging,
                               const Style& style) {
    ResolvedStyle resolved;
    resolved.Background = WithAlphaValue(theme.Colors.TextSecondary, 0.25f);
    resolved.Foreground = dragging ? theme.Colors.Primary
                                   : WithAlphaValue(theme.Colors.TextSecondary, 0.7f);
    resolved.BorderColor = Color::Transparent();
    resolved.BorderWidth = 0.0f;
    resolved.CornerRadius = theme.Components.ScrollBar.TrackRadius;
    resolved.Text = ResolveTextStyle(theme, TypographyRole::Body, style);
    resolved.TrackHeight = theme.Components.ScrollBar.TrackWidth;
    resolved.ThumbRadius = theme.Components.ScrollBar.TrackRadius;
    resolved.BoxSize = theme.Components.ScrollBar.ThumbMinLength;
    resolved.Accent = resolved.Foreground;
    ApplyStyleOverrides(resolved, style, states, theme);
    resolved.Accent = resolved.Foreground;
    return resolved;
}

ResolvedStyle ResolveProgressBar(const Theme& theme, const VisualStateSet& states, const Style& style) {
    ResolvedStyle resolved;
    resolved.Background = theme.Colors.SurfaceVariant;
    resolved.Foreground = theme.Colors.TextPrimary;
    resolved.BorderColor = theme.Colors.Border;
    resolved.BorderWidth = 0.0f;
    resolved.CornerRadius = theme.Radius.Full;
    resolved.Text = ResolveTextStyle(theme, TypographyRole::Body, style);
    resolved.TrackHeight = theme.Components.ProgressBar.TrackHeight;
    resolved.MinHeight = theme.Components.ProgressBar.TrackHeight;
    resolved.Height = resolved.MinHeight;
    resolved.Fill = theme.Colors.Primary;
    resolved.FillAlt = LerpColor(theme.Colors.Primary, Color::Black(), 0.25f);
    resolved.Accent = theme.Colors.Primary;
    ApplyStyleOverrides(resolved, style, WithoutPointerStates(states), theme);
    return resolved;
}

ResolvedStyle ResolveLabel(const Theme& theme, TypographyRole role, const VisualStateSet& states,
                           const Style& style) {
    ResolvedStyle resolved;
    resolved.Background = Color::Transparent();
    resolved.Foreground = theme.Colors.TextPrimary;
    resolved.BorderColor = Color::Transparent();
    resolved.BorderWidth = 0.0f;
    resolved.CornerRadius = theme.Radius.Small;
    resolved.Text = ResolveTextStyle(theme, role, style);
    ApplyStyleOverrides(resolved, style, WithoutPointerStates(states), theme);
    return resolved;
}

ResolvedStyle ResolvePanel(const Theme& theme, SurfaceKind kind, const VisualStateSet& states,
                           const Style& style) {
    ResolvedStyle resolved;
    switch (kind) {
        case SurfaceKind::Background: resolved.Background = theme.Colors.Background; break;
        case SurfaceKind::Surface: resolved.Background = theme.Colors.Surface; break;
        case SurfaceKind::SurfaceVariant: resolved.Background = theme.Colors.SurfaceVariant; break;
        case SurfaceKind::SurfaceElevated: resolved.Background = theme.Colors.SurfaceElevated; break;
    }
    resolved.Foreground = theme.Colors.TextPrimary;
    resolved.BorderColor = theme.Colors.Border;
    resolved.BorderWidth = std::max({style.Border.Left, style.Border.Top, style.Border.Right,
                                     style.Border.Bottom});
    resolved.CornerRadius = theme.Radius.Small;
    resolved.Text = ResolveTextStyle(theme, TypographyRole::Body, style);
    ApplyStyleOverrides(resolved, style, WithoutPointerStates(states), theme);
    return resolved;
}

ResolvedStyle ResolveSeparator(const Theme& theme, const VisualStateSet& states, const Style& style) {
    ResolvedStyle resolved;
    resolved.Background = theme.Colors.Border;
    resolved.Foreground = theme.Colors.Border;
    resolved.BorderColor = theme.Colors.Border;
    resolved.BorderWidth = theme.Borders.Width;
    resolved.CornerRadius = 0.0f;
    resolved.Text = ResolveTextStyle(theme, TypographyRole::Body, style);
    ApplyStyleOverrides(resolved, style, WithoutPointerStates(states), theme);
    if (states.Disabled && !style.Background.has_value()) {
        resolved.Background = theme.Colors.DisabledContainer;
    }
    return resolved;
}

ResolvedStyle ResolvePopup(const Theme& theme, const VisualStateSet& states, const Style& style) {
    ResolvedStyle resolved;
    resolved.Background = theme.Colors.SurfaceElevated;
    resolved.Foreground = theme.Colors.TextPrimary;
    resolved.BorderColor = theme.Colors.Border;
    resolved.BorderWidth = theme.Borders.Width;
    resolved.CornerRadius = theme.Radius.Medium;
    resolved.Text = ResolveTextStyle(theme, TypographyRole::Body, style);
    resolved.Shadow = theme.Elevation.Medium;
    resolved.UseShadow = true;
    ApplyStyleOverrides(resolved, style, WithoutPointerStates(states), theme);
    return resolved;
}

} // namespace modusui
