#pragma once

namespace modusui {

struct SpacingTokens {
    float None = 0.0f;
    float XSmall = 2.0f;
    float Small = 4.0f;
    float Medium = 8.0f;
    float Large = 12.0f;
    float XLarge = 16.0f;
    float XXLarge = 24.0f;

    bool operator==(const SpacingTokens&) const = default;
};

} // namespace modusui
