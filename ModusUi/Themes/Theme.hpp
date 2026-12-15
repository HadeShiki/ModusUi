#pragma once

#include "Tokens/Colors.hpp"
#include "Tokens/ComponentTokens.hpp"
#include "Tokens/Density.hpp"
#include "Tokens/Elevation.hpp"
#include "Tokens/Motion.hpp"
#include "Tokens/Radius.hpp"
#include "Tokens/Spacing.hpp"
#include "Tokens/Typography.hpp"

namespace modusui {

enum class ThemeKind { Dark, Light, Minimal };

struct Theme {
    ColorTokens Colors;
    TypographyTokens Typography;
    SpacingTokens Spacing;
    RadiusTokens Radius;
    BorderTokens Borders;
    ElevationTokens Elevation;
    MotionTokens Motion;
    ComponentTokens Components;
    Density DensityProfile = Density::Comfortable;
    ThemeKind Kind = ThemeKind::Dark;

    static Theme Create(ThemeKind kind, Density density = Density::Comfortable);
    static Theme Dark(Density density = Density::Comfortable);
    static Theme Light(Density density = Density::Comfortable);
    static Theme Minimal(Density density = Density::Comfortable);
};

void ApplyDensity(Theme& theme, Density density);

} // namespace modusui
