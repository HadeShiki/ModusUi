#pragma once

namespace modusui {

struct ShadowStyle {
    float OffsetY = 0.0f;
    float Spread = 0.0f;
    float Alpha = 0.0f;

    bool operator==(const ShadowStyle&) const = default;
};

struct ElevationTokens {
    ShadowStyle None = {};
    ShadowStyle Low = {2.0f, 2.0f, 0.25f};
    ShadowStyle Medium = {4.0f, 4.0f, 0.30f};
    ShadowStyle High = {8.0f, 8.0f, 0.35f};

    bool operator==(const ElevationTokens&) const = default;
};

} // namespace modusui
