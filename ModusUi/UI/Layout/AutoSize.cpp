#include "AutoSize.hpp"

#include <algorithm>

namespace modusui::ui {

AutoSizeState ComputeAutoSize(Size logicalSize, const AutoSizeSettings& settings) {
    AutoSizeState state;
    if (logicalSize.W <= 0.0f || logicalSize.H <= 0.0f) {
        return state;
    }
    if (logicalSize.W < settings.CompactMaxWidth) {
        state.Class = SizeClass::Compact;
    } else if (logicalSize.W >= settings.WideMinWidth) {
        state.Class = SizeClass::Wide;
    }
    if (settings.Enabled && settings.ReferenceSize.W > 0.0f && settings.ReferenceSize.H > 0.0f) {
        const float fit = std::min(logicalSize.W / settings.ReferenceSize.W,
                                   logicalSize.H / settings.ReferenceSize.H);
        state.Scale = std::clamp(fit, settings.MinScale, settings.MaxScale);
    }
    return state;
}

Density DensityForSizeClass(SizeClass sizeClass) {
    switch (sizeClass) {
        case SizeClass::Compact: return Density::Compact;
        case SizeClass::Wide: return Density::Spacious;
        case SizeClass::Regular: return Density::Comfortable;
    }
    return Density::Comfortable;
}

const char* SizeClassName(SizeClass sizeClass) {
    switch (sizeClass) {
        case SizeClass::Compact: return "Compact";
        case SizeClass::Wide: return "Wide";
        case SizeClass::Regular: return "Regular";
    }
    return "Regular";
}

} // namespace modusui::ui
