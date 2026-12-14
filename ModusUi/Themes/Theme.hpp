#pragma once

#include "../Core/Object/BasicTypes.hpp"

namespace modusui {

struct Theme {
    Color Background = Color::FromHex(0x141519);
    Color Surface = Color::FromHex(0x1E2026);
    Color SurfaceAlt = Color::FromHex(0x2A2D36);
    Color Text = Color::FromHex(0xE8E9EC);
    Color TextMuted = Color::FromHex(0x9BA0AE);
    Color Accent = Color::FromHex(0x4C8DFF);
    Color AccentText = Color::FromHex(0xFFFFFF);
    Color Border = Color::FromHex(0x3A3E4A);
    Color BorderStrong = Color::FromHex(0x555B6B);
    Color FocusRing = Color::FromHex(0x7FB0FF);
    Color Danger = Color::FromHex(0xE5534B);
    Color Success = Color::FromHex(0x3FB950);

    float CornerRadius = 6.0f;
    float SmallRadius = 4.0f;
    float BorderWidth = 1.0f;
    float Padding = 8.0f;
    float Spacing = 8.0f;
    float FontSize = 14.0f;
    float ControlHeight = 32.0f;

    static Theme Dark();
    static Theme Light();
};

} // namespace modusui
