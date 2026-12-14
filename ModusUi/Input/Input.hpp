#pragma once

#include "../Core/Event/Event.hpp"

#include <array>
#include <unordered_set>

namespace modusui {

struct DragSession {
    bool Active = false;
    int Button = -1;
    Point Start{};
    Point Current{};
    bool IsDragging(float threshold = 4.0f) const {
        if (!Active) {
            return false;
        }
        const float dx = Current.X - Start.X;
        const float dy = Current.Y - Start.Y;
        return dx * dx + dy * dy >= threshold * threshold;
    }
    Point Delta() const { return {Current.X - Start.X, Current.Y - Start.Y}; }
};

class InputState {
public:
    void Apply(const Event& event);
    Point MousePosition() const { return MousePos; }
    bool IsMouseDown(int button) const {
        return button >= 0 && button < 8 && MouseButtons[static_cast<std::size_t>(button)];
    }
    bool IsKeyDown(Key key) const { return KeysDown.contains(key); }
    int Modifiers() const { return Mods; }
    const DragSession& Drag() const { return DragValue; }
    float WheelAccumulatorY() const { return WheelY; }
    void ConsumeWheel() { WheelY = 0.0f; }

private:
    Point MousePos{};
    std::array<bool, 8> MouseButtons{};
    std::unordered_set<Key> KeysDown;
    int Mods = 0;
    DragSession DragValue;
    float WheelY = 0.0f;
};

} // namespace modusui
