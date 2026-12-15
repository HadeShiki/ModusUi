#pragma once

namespace modusui {

enum class Density { Compact, Comfortable, Spacious };

inline float DensitySpacingScale(Density density) {
    switch (density) {
        case Density::Compact: return 0.75f;
        case Density::Comfortable: return 1.0f;
        case Density::Spacious: return 1.25f;
    }
    return 1.0f;
}

inline float DensityHeightDelta(Density density) {
    switch (density) {
        case Density::Compact: return -4.0f;
        case Density::Comfortable: return 0.0f;
        case Density::Spacious: return 6.0f;
    }
    return 0.0f;
}

inline float DensityPaddingScale(Density density) {
    switch (density) {
        case Density::Compact: return 0.85f;
        case Density::Comfortable: return 1.0f;
        case Density::Spacious: return 1.15f;
    }
    return 1.0f;
}

} // namespace modusui
