#pragma once

namespace modusui {

struct RadiusTokens {
    float None = 0.0f;
    float Small = 4.0f;
    float Medium = 6.0f;
    float Large = 10.0f;
    float XLarge = 14.0f;
    float Full = 10000.0f;

    bool operator==(const RadiusTokens&) const = default;
};

struct BorderTokens {
    float Width = 1.0f;
    float StrongWidth = 1.5f;
    float FocusWidth = 2.0f;

    bool operator==(const BorderTokens&) const = default;
};

} // namespace modusui
