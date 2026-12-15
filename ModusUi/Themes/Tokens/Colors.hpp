#pragma once

#include "../../Core/Object/BasicTypes.hpp"

namespace modusui {

inline Color WithAlphaValue(Color color, float alpha) {
    color.A = alpha;
    return color;
}

struct ColorTokens {
    Color Primary = Color::FromHex(0x4C8DFF);
    Color Secondary = Color::FromHex(0x2A2D36);
    Color Tertiary = Color::FromHex(0x23252E);
    Color OnPrimary = Color::White();
    Color OnSecondary = Color::FromHex(0xE8E9EC);
    Color OnTertiary = Color::FromHex(0xE8E9EC);

    Color Background = Color::FromHex(0x141519);
    Color Surface = Color::FromHex(0x1E2026);
    Color SurfaceVariant = Color::FromHex(0x2A2D36);
    Color SurfaceElevated = Color::FromHex(0x262A33);

    Color TextPrimary = Color::FromHex(0xE8E9EC);
    Color TextSecondary = Color::FromHex(0x9BA0AE);
    Color TextTertiary = Color::FromHex(0x6E7382);

    Color Border = Color::FromHex(0x3A3E4A);
    Color BorderStrong = Color::FromHex(0x555B6B);
    Color Focus = Color::FromHex(0x7FB0FF);

    Color Success = Color::FromHex(0x3FB950);
    Color Warning = Color::FromHex(0xD29922);
    Color Danger = Color::FromHex(0xE5534B);
    Color OnSuccess = Color::White();
    Color OnWarning = Color::FromHex(0x1B1E26);
    Color OnDanger = Color::White();

    Color DisabledContainer = Color::FromHex(0x23252E);
    Color DisabledContent = Color::FromHex(0x5F6572);

    Color HoverOverlay = {1.0f, 1.0f, 1.0f, 0.08f};
    Color PressedOverlay = {0.0f, 0.0f, 0.0f, 0.18f};
    Color SelectedOverlay = {0.298f, 0.553f, 1.0f, 0.20f};

    bool operator==(const ColorTokens&) const = default;
};

} // namespace modusui
