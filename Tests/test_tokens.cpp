#include <ModusUi/Themes/Theme.hpp>

#include <doctest/doctest.h>

using namespace modusui;

TEST_CASE("Dark theme tokens carry the established palette") {
    const Theme theme = Theme::Dark();
    REQUIRE(theme.Colors.Background == Color::FromHex(0x141519));
    REQUIRE(theme.Colors.Surface == Color::FromHex(0x1E2026));
    REQUIRE(theme.Colors.SurfaceVariant == Color::FromHex(0x2A2D36));
    REQUIRE(theme.Colors.TextPrimary == Color::FromHex(0xE8E9EC));
    REQUIRE(theme.Colors.TextSecondary == Color::FromHex(0x9BA0AE));
    REQUIRE(theme.Colors.Primary == Color::FromHex(0x4C8DFF));
    REQUIRE(theme.Colors.Border == Color::FromHex(0x3A3E4A));
    REQUIRE(theme.Colors.Focus == Color::FromHex(0x7FB0FF));
    REQUIRE(theme.Colors.DisabledContainer == Color::FromHex(0x23252E));
    REQUIRE(theme.Colors.DisabledContent == Color::FromHex(0x5F6572));
    REQUIRE(theme.DensityProfile == Density::Comfortable);
}

TEST_CASE("Light theme overrides semantic colors only") {
    const Theme dark = Theme::Dark();
    const Theme light = Theme::Light();
    REQUIRE(light.Colors.Background == Color::FromHex(0xF2F3F5));
    REQUIRE(light.Colors.Surface == Color::White());
    REQUIRE(light.Colors.TextPrimary == Color::FromHex(0x1B1E26));
    REQUIRE(light.Colors.Primary == dark.Colors.Primary);
    REQUIRE(light.Colors.HoverOverlay.A == doctest::Approx(0.06f));
    REQUIRE(light.Colors.PressedOverlay.A == doctest::Approx(0.12f));
    REQUIRE(light.Colors.SelectedOverlay.A == doctest::Approx(0.18f));
    REQUIRE(light.Typography == dark.Typography);
    REQUIRE(light.Spacing == dark.Spacing);
}

TEST_CASE("Minimal theme is darker, squarer, and desaturated") {
    const Theme dark = Theme::Dark();
    const Theme minimal = Theme::Minimal();
    REQUIRE(minimal.Radius.Medium < dark.Radius.Medium);
    REQUIRE(minimal.Radius.Small < dark.Radius.Small);
    REQUIRE(minimal.Colors.Primary != dark.Colors.Primary);
    REQUIRE(minimal.Colors.Background != dark.Colors.Background);
    REQUIRE(minimal.Elevation.Medium.Alpha < dark.Elevation.Medium.Alpha);
}

TEST_CASE("Density scales spacing, heights, and padding in factories") {
    const Theme comfortable = Theme::Dark(Density::Comfortable);
    const Theme compact = Theme::Dark(Density::Compact);
    const Theme spacious = Theme::Dark(Density::Spacious);
    REQUIRE(compact.Spacing.Medium < comfortable.Spacing.Medium);
    REQUIRE(spacious.Spacing.Medium > comfortable.Spacing.Medium);
    REQUIRE(compact.Components.Button.HeightMedium == doctest::Approx(28.0f));
    REQUIRE(spacious.Components.Button.HeightMedium == doctest::Approx(38.0f));
    REQUIRE(compact.Components.TextField.HeightMedium == doctest::Approx(28.0f));
    REQUIRE(compact.Components.Button.PaddingMedium.Left < comfortable.Components.Button.PaddingMedium.Left);
    REQUIRE(spacious.Components.Button.PaddingMedium.Left > comfortable.Components.Button.PaddingMedium.Left);
    REQUIRE(compact.DensityProfile == Density::Compact);
    REQUIRE(spacious.DensityProfile == Density::Spacious);
}

TEST_CASE("Typography roles are distinct and addressable") {
    const TypographyTokens tokens;
    REQUIRE(tokens.Role(TypographyRole::Body) == tokens.Body);
    REQUIRE(tokens.Role(TypographyRole::Heading) == tokens.Heading);
    REQUIRE(tokens.Heading.Size == doctest::Approx(20.0f));
    REQUIRE(tokens.Heading.Weight == FontWeight::Bold);
    REQUIRE(tokens.Body.Size == doctest::Approx(14.0f));
    REQUIRE(tokens.Body.Weight == FontWeight::Regular);
    REQUIRE(tokens.Button.Weight == FontWeight::Medium);
    REQUIRE(tokens.Overline.LetterSpacing > 0.0f);
    REQUIRE(tokens.Display.Size > tokens.Heading.Size);
}

TEST_CASE("Spacing radius elevation scales are ordered") {
    const SpacingTokens spacing;
    REQUIRE(spacing.None < spacing.XSmall);
    REQUIRE(spacing.XSmall < spacing.Small);
    REQUIRE(spacing.Small < spacing.Medium);
    REQUIRE(spacing.Medium < spacing.Large);
    REQUIRE(spacing.Large < spacing.XLarge);
    REQUIRE(spacing.XLarge < spacing.XXLarge);

    const RadiusTokens radius;
    REQUIRE(radius.None < radius.Small);
    REQUIRE(radius.Small < radius.Medium);
    REQUIRE(radius.Medium < radius.Large);
    REQUIRE(radius.Large < radius.XLarge);
    REQUIRE(radius.XLarge < radius.Full);

    const ElevationTokens elevation;
    REQUIRE(elevation.None.Alpha == doctest::Approx(0.0f));
    REQUIRE(elevation.Low.Alpha > 0.0f);
    REQUIRE(elevation.Low.Alpha < elevation.Medium.Alpha);
    REQUIRE(elevation.Medium.Alpha < elevation.High.Alpha);
}

TEST_CASE("Component token sizes increase with size") {
    const ComponentTokens components;
    REQUIRE(components.Button.Height(ComponentSize::Small) <
            components.Button.Height(ComponentSize::Medium));
    REQUIRE(components.Button.Height(ComponentSize::Medium) <
            components.Button.Height(ComponentSize::Large));
    REQUIRE(components.TextField.Height(ComponentSize::Small) <
            components.TextField.Height(ComponentSize::Medium));
    REQUIRE(components.CheckBox.BoxSize == doctest::Approx(18.0f));
    REQUIRE(components.ProgressBar.TrackHeight == doctest::Approx(8.0f));
}
