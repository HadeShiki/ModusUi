#pragma once

#include "../../Core/Object/BasicTypes.hpp"

#include <string>

namespace modusui::ui {

enum class AccessibleRole {
    None,
    Panel,
    Button,
    Label,
    TextBox,
    CheckBox,
    RadioButton,
    Slider,
    ProgressBar,
    List,
    Tab,
    Menu,
    Image
};

struct AccessibleInfo {
    AccessibleRole Role = AccessibleRole::Panel;
    std::string Label;
    bool Focusable = false;
    bool Enabled = true;
    bool Checked = false;
    bool Selected = false;
};

} // namespace modusui::ui
