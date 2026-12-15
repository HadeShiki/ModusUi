#pragma once

#include "../../Core/Object/BasicTypes.hpp"
#include "../../Themes/Tokens/Density.hpp"

namespace modusui::ui {

enum class SizeClass { Compact, Regular, Wide };

struct AutoSizeSettings {
    bool Enabled = true;
    Size ReferenceSize{1280.0f, 720.0f};
    float MinScale = 0.5f;
    float MaxScale = 2.5f;
    float CompactMaxWidth = 720.0f;
    float WideMinWidth = 1200.0f;
    bool AutoDensity = true;
};

struct AutoSizeState {
    float Scale = 1.0f;
    SizeClass Class = SizeClass::Regular;
};

AutoSizeState ComputeAutoSize(Size logicalSize, const AutoSizeSettings& settings);
Density DensityForSizeClass(SizeClass sizeClass);
const char* SizeClassName(SizeClass sizeClass);

} // namespace modusui::ui
