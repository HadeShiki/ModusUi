#include "Theme.hpp"

#include <algorithm>

namespace modusui {
namespace {

void ScaleEdges(Edges& edges, float scale) {
    edges.Left *= scale;
    edges.Top *= scale;
    edges.Right *= scale;
    edges.Bottom *= scale;
}

float ScaledHeight(float height, float delta) {
    return std::max(20.0f, height + delta);
}

} // namespace

void ApplyDensity(Theme& theme, Density density) {
    theme.DensityProfile = density;
    const float spacingScale = DensitySpacingScale(density);
    if (spacingScale != 1.0f) {
        theme.Spacing.None *= spacingScale;
        theme.Spacing.XSmall *= spacingScale;
        theme.Spacing.Small *= spacingScale;
        theme.Spacing.Medium *= spacingScale;
        theme.Spacing.Large *= spacingScale;
        theme.Spacing.XLarge *= spacingScale;
        theme.Spacing.XXLarge *= spacingScale;
    }
    const float heightDelta = DensityHeightDelta(density);
    if (heightDelta != 0.0f) {
        theme.Components.Button.HeightSmall = ScaledHeight(theme.Components.Button.HeightSmall, heightDelta);
        theme.Components.Button.HeightMedium = ScaledHeight(theme.Components.Button.HeightMedium, heightDelta);
        theme.Components.Button.HeightLarge = ScaledHeight(theme.Components.Button.HeightLarge, heightDelta);
        theme.Components.TextField.HeightSmall = ScaledHeight(theme.Components.TextField.HeightSmall, heightDelta);
        theme.Components.TextField.HeightMedium = ScaledHeight(theme.Components.TextField.HeightMedium, heightDelta);
        theme.Components.TextField.HeightLarge = ScaledHeight(theme.Components.TextField.HeightLarge, heightDelta);
    }
    const float paddingScale = DensityPaddingScale(density);
    if (paddingScale != 1.0f) {
        ScaleEdges(theme.Components.Button.PaddingSmall, paddingScale);
        ScaleEdges(theme.Components.Button.PaddingMedium, paddingScale);
        ScaleEdges(theme.Components.Button.PaddingLarge, paddingScale);
        ScaleEdges(theme.Components.TextField.PaddingSmall, paddingScale);
        ScaleEdges(theme.Components.TextField.PaddingMedium, paddingScale);
        ScaleEdges(theme.Components.TextField.PaddingLarge, paddingScale);
    }
}

Theme Theme::Create(ThemeKind kind, Density density) {
    switch (kind) {
        case ThemeKind::Light: return Light(density);
        case ThemeKind::Minimal: return Minimal(density);
        case ThemeKind::Dark: return Dark(density);
    }
    return Dark(density);
}

Theme Theme::Dark(Density density) {
    Theme theme;
    theme.Kind = ThemeKind::Dark;
    ApplyDensity(theme, density);
    return theme;
}

Theme Theme::Light(Density density) {
    Theme theme;
    theme.Kind = ThemeKind::Light;
    theme.Colors.Primary = Color::FromHex(0x4C8DFF);
    theme.Colors.Secondary = Color::FromHex(0xE6E8EC);
    theme.Colors.Tertiary = Color::FromHex(0xEDEFF2);
    theme.Colors.OnPrimary = Color::White();
    theme.Colors.OnSecondary = Color::FromHex(0x1B1E26);
    theme.Colors.OnTertiary = Color::FromHex(0x1B1E26);
    theme.Colors.Background = Color::FromHex(0xF2F3F5);
    theme.Colors.Surface = Color::FromHex(0xFFFFFF);
    theme.Colors.SurfaceVariant = Color::FromHex(0xE6E8EC);
    theme.Colors.SurfaceElevated = Color::FromHex(0xFFFFFF);
    theme.Colors.TextPrimary = Color::FromHex(0x1B1E26);
    theme.Colors.TextSecondary = Color::FromHex(0x5C6373);
    theme.Colors.TextTertiary = Color::FromHex(0x8A919F);
    theme.Colors.Border = Color::FromHex(0xC9CED8);
    theme.Colors.BorderStrong = Color::FromHex(0x9AA2B2);
    theme.Colors.Focus = Color::FromHex(0x2F6FDE);
    theme.Colors.DisabledContainer = Color::FromHex(0xEDEFF2);
    theme.Colors.DisabledContent = Color::FromHex(0x9AA2B2);
    theme.Colors.HoverOverlay = {0.0f, 0.0f, 0.0f, 0.06f};
    theme.Colors.PressedOverlay = {0.0f, 0.0f, 0.0f, 0.12f};
    theme.Colors.SelectedOverlay = {0.298f, 0.553f, 1.0f, 0.18f};
    ApplyDensity(theme, density);
    return theme;
}

Theme Theme::Minimal(Density density) {
    Theme theme;
    theme.Kind = ThemeKind::Minimal;
    theme.Colors.Primary = Color::FromHex(0x6E7A8A);
    theme.Colors.Secondary = Color::FromHex(0x1E1F24);
    theme.Colors.Tertiary = Color::FromHex(0x17181C);
    theme.Colors.OnPrimary = Color::White();
    theme.Colors.OnSecondary = Color::FromHex(0xE6E6E6);
    theme.Colors.OnTertiary = Color::FromHex(0xE6E6E6);
    theme.Colors.Background = Color::FromHex(0x101114);
    theme.Colors.Surface = Color::FromHex(0x17181C);
    theme.Colors.SurfaceVariant = Color::FromHex(0x1E1F24);
    theme.Colors.SurfaceElevated = Color::FromHex(0x23242A);
    theme.Colors.TextPrimary = Color::FromHex(0xE6E6E6);
    theme.Colors.TextSecondary = Color::FromHex(0x9A9A9A);
    theme.Colors.TextTertiary = Color::FromHex(0x6F6F6F);
    theme.Colors.Border = Color::FromHex(0x2E2F36);
    theme.Colors.BorderStrong = Color::FromHex(0x3D3E47);
    theme.Colors.Focus = Color::FromHex(0x8A95A5);
    theme.Colors.Success = Color::FromHex(0x5A7D5A);
    theme.Colors.Warning = Color::FromHex(0x9A8465);
    theme.Colors.Danger = Color::FromHex(0x9A5A5A);
    theme.Colors.DisabledContainer = Color::FromHex(0x1A1B20);
    theme.Colors.DisabledContent = Color::FromHex(0x55565E);
    theme.Colors.HoverOverlay = {1.0f, 1.0f, 1.0f, 0.06f};
    theme.Colors.PressedOverlay = {0.0f, 0.0f, 0.0f, 0.18f};
    theme.Colors.SelectedOverlay = {0.431f, 0.478f, 0.541f, 0.20f};
    theme.Radius.Small = 2.0f;
    theme.Radius.Medium = 3.0f;
    theme.Radius.Large = 4.0f;
    theme.Radius.XLarge = 6.0f;
    theme.Elevation.Low.Alpha = 0.20f;
    theme.Elevation.Medium.Alpha = 0.25f;
    theme.Elevation.High.Alpha = 0.30f;
    ApplyDensity(theme, density);
    return theme;
}

} // namespace modusui
