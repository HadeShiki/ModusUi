#pragma once

#include "../../Core/Object/BasicTypes.hpp"

namespace modusui {

enum class ComponentSize { Small, Medium, Large };
enum class ButtonVariant { Primary, Secondary, Ghost, Outline, Danger };
enum class SurfaceKind { Background, Surface, SurfaceVariant, SurfaceElevated };

struct ButtonTokens {
    float HeightSmall = 26.0f;
    float HeightMedium = 32.0f;
    float HeightLarge = 38.0f;
    Edges PaddingSmall = {10.0f, 5.0f, 10.0f, 5.0f};
    Edges PaddingMedium = {14.0f, 7.0f, 14.0f, 7.0f};
    Edges PaddingLarge = {18.0f, 8.0f, 18.0f, 8.0f};

    float Height(ComponentSize size) const {
        switch (size) {
            case ComponentSize::Small: return HeightSmall;
            case ComponentSize::Medium: return HeightMedium;
            case ComponentSize::Large: return HeightLarge;
        }
        return HeightMedium;
    }
    Edges Padding(ComponentSize size) const {
        switch (size) {
            case ComponentSize::Small: return PaddingSmall;
            case ComponentSize::Medium: return PaddingMedium;
            case ComponentSize::Large: return PaddingLarge;
        }
        return PaddingMedium;
    }
    bool operator==(const ButtonTokens&) const = default;
};

struct TextFieldTokens {
    float HeightSmall = 26.0f;
    float HeightMedium = 32.0f;
    float HeightLarge = 38.0f;
    Edges PaddingSmall = {8.0f, 4.0f, 8.0f, 4.0f};
    Edges PaddingMedium = {10.0f, 6.0f, 10.0f, 6.0f};
    Edges PaddingLarge = {12.0f, 6.0f, 12.0f, 6.0f};

    float Height(ComponentSize size) const {
        switch (size) {
            case ComponentSize::Small: return HeightSmall;
            case ComponentSize::Medium: return HeightMedium;
            case ComponentSize::Large: return HeightLarge;
        }
        return HeightMedium;
    }
    Edges Padding(ComponentSize size) const {
        switch (size) {
            case ComponentSize::Small: return PaddingSmall;
            case ComponentSize::Medium: return PaddingMedium;
            case ComponentSize::Large: return PaddingLarge;
        }
        return PaddingMedium;
    }
    bool operator==(const TextFieldTokens&) const = default;
};

struct CheckBoxTokens {
    float BoxSize = 18.0f;
    float CornerRadius = 4.0f;
    float CheckStroke = 2.0f;
    float BorderWidth = 1.0f;
    float Gap = 10.0f;

    bool operator==(const CheckBoxTokens&) const = default;
};

struct RadioTokens {
    float Diameter = 18.0f;
    float InnerRatio = 0.28f;
    float Stroke = 1.0f;
    float Gap = 10.0f;

    bool operator==(const RadioTokens&) const = default;
};

struct SliderTokens {
    float TrackHeight = 4.0f;
    float ThumbRadius = 7.0f;
    float ThumbStroke = 2.0f;
    float TrackHitHeight = 16.0f;

    bool operator==(const SliderTokens&) const = default;
};

struct ScrollBarTokens {
    float TrackWidth = 10.0f;
    float TrackRadius = 5.0f;
    float ThumbMinLength = 24.0f;

    bool operator==(const ScrollBarTokens&) const = default;
};

struct ProgressBarTokens {
    float TrackHeight = 8.0f;

    bool operator==(const ProgressBarTokens&) const = default;
};

struct ComboBoxTokens {
    float ChevronSize = 5.0f;

    bool operator==(const ComboBoxTokens&) const = default;
};

struct ComponentTokens {
    ButtonTokens Button;
    TextFieldTokens TextField;
    CheckBoxTokens CheckBox;
    RadioTokens Radio;
    SliderTokens Slider;
    ScrollBarTokens ScrollBar;
    ProgressBarTokens ProgressBar;
    ComboBoxTokens ComboBox;

    bool operator==(const ComponentTokens&) const = default;
};

} // namespace modusui
