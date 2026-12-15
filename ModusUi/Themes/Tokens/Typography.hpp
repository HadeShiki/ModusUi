#pragma once

#include <string>

namespace modusui {

enum class FontWeight { Regular, Medium, Bold };

struct TextStyle {
    std::string Family = "sans";
    FontWeight Weight = FontWeight::Regular;
    float Size = 14.0f;
    float LineHeight = 1.25f;
    float LetterSpacing = 0.0f;

    bool operator==(const TextStyle&) const = default;
};

enum class TypographyRole { Display, Heading, Subheading, Body, BodySmall, Label, Caption, Button, Overline };

struct TypographyTokens {
    TextStyle Display = {"sans", FontWeight::Bold, 28.0f, 1.15f, 0.0f};
    TextStyle Heading = {"sans", FontWeight::Bold, 20.0f, 1.20f, 0.0f};
    TextStyle Subheading = {"sans", FontWeight::Medium, 16.0f, 1.25f, 0.0f};
    TextStyle Body = {"sans", FontWeight::Regular, 14.0f, 1.25f, 0.0f};
    TextStyle BodySmall = {"sans", FontWeight::Regular, 12.0f, 1.30f, 0.0f};
    TextStyle Label = {"sans", FontWeight::Medium, 13.0f, 1.25f, 0.0f};
    TextStyle Caption = {"sans", FontWeight::Regular, 11.0f, 1.30f, 0.0f};
    TextStyle Button = {"sans", FontWeight::Medium, 14.0f, 1.25f, 0.0f};
    TextStyle Overline = {"sans", FontWeight::Bold, 11.0f, 1.30f, 1.1f};

    TextStyle Role(TypographyRole role) const {
        switch (role) {
            case TypographyRole::Display: return Display;
            case TypographyRole::Heading: return Heading;
            case TypographyRole::Subheading: return Subheading;
            case TypographyRole::Body: return Body;
            case TypographyRole::BodySmall: return BodySmall;
            case TypographyRole::Label: return Label;
            case TypographyRole::Caption: return Caption;
            case TypographyRole::Button: return Button;
            case TypographyRole::Overline: return Overline;
        }
        return Body;
    }

    bool operator==(const TypographyTokens&) const = default;
};

} // namespace modusui
