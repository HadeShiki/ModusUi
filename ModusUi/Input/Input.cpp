#include "Input.hpp"

namespace modusui {

void InputState::Apply(const Event& event) {
    if (const auto* pos = std::get_if<MousePositionEvent>(&event)) {
        MousePos = pos->Position;
        if (DragValue.Active) {
            DragValue.Current = pos->Position;
        }
    } else if (const auto* button = std::get_if<MouseButtonEvent>(&event)) {
        MousePos = button->Position;
        Mods = button->Modifiers;
        if (button->Button >= 0 && button->Button < 8) {
            MouseButtons[static_cast<std::size_t>(button->Button)] = button->Down;
        }
        if (button->Down) {
            DragValue = DragSession{true, button->Button, button->Position, button->Position};
        } else if (DragValue.Active && DragValue.Button == button->Button) {
            DragValue.Active = false;
            DragValue.Current = button->Position;
        }
    } else if (const auto* wheel = std::get_if<MouseWheelEvent>(&event)) {
        MousePos = wheel->Position;
        WheelY += wheel->DeltaY;
    } else if (const auto* key = std::get_if<KeyEvent>(&event)) {
        Mods = key->Modifiers;
        if (key->Action == KeyRelease) {
            KeysDown.erase(key->Code);
        } else {
            KeysDown.insert(key->Code);
        }
    }
}

} // namespace modusui
