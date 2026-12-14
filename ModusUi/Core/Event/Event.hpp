#pragma once

#include "../Object/BasicTypes.hpp"

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace modusui {

enum class Key : int {
    Unknown = 0,
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
    Space, Enter, Escape, Tab, Backspace, Delete,
    Left, Right, Up, Down, Home, End, PageUp, PageDown,
    Shift, Control, Alt, Super,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12
};

enum KeyAction : int { KeyRelease = 0, KeyPress = 1, KeyRepeat = 2 };

enum Modifiers : int {
    ModNone = 0,
    ModShift = 1 << 0,
    ModControl = 1 << 1,
    ModAlt = 1 << 2,
    ModSuper = 1 << 3
};

struct MousePositionEvent {
    Point Position;
};

struct MouseButtonEvent {
    Point Position;
    int Button = 0;
    bool Down = false;
    int Modifiers = 0;
};

struct MouseWheelEvent {
    Point Position;
    float DeltaX = 0.0f;
    float DeltaY = 0.0f;
};

struct KeyEvent {
    Key Code = Key::Unknown;
    int Action = KeyPress;
    int Modifiers = 0;
};

struct CharEvent {
    std::uint32_t Codepoint = 0;
};

struct ResizeEvent {
    Size Logical;
    Size Physical;
    float Scale = 1.0f;
};

struct FocusEvent {
    bool Focused = false;
};

struct CloseEvent {};

struct DropFilesEvent {
    std::vector<std::string> Paths;
};

using Event = std::variant<MousePositionEvent, MouseButtonEvent, MouseWheelEvent, KeyEvent,
                           CharEvent, ResizeEvent, FocusEvent, CloseEvent, DropFilesEvent>;

} // namespace modusui
