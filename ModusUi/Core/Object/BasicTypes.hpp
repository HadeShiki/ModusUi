#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace modusui {

struct Color {
    float R = 1.0f;
    float G = 1.0f;
    float B = 1.0f;
    float A = 1.0f;

    static constexpr Color Transparent() { return {0.0f, 0.0f, 0.0f, 0.0f}; }
    static constexpr Color Black() { return {0.0f, 0.0f, 0.0f, 1.0f}; }
    static constexpr Color White() { return {1.0f, 1.0f, 1.0f, 1.0f}; }

    static Color FromHex(std::uint32_t rgb) {
        return {((rgb >> 16) & 0xFF) / 255.0f, ((rgb >> 8) & 0xFF) / 255.0f,
                (rgb & 0xFF) / 255.0f, 1.0f};
    }

    bool operator==(const Color&) const = default;
};

inline Color LerpColor(const Color& from, const Color& to, float t) {
    return {from.R + (to.R - from.R) * t, from.G + (to.G - from.G) * t,
            from.B + (to.B - from.B) * t, from.A + (to.A - from.A) * t};
}

struct Point {
    float X = 0.0f;
    float Y = 0.0f;
    bool operator==(const Point&) const = default;
};

struct Size {
    float W = 0.0f;
    float H = 0.0f;
    bool operator==(const Size&) const = default;
};

struct Rect {
    float X = 0.0f;
    float Y = 0.0f;
    float W = 0.0f;
    float H = 0.0f;

    float Right() const { return X + W; }
    float Bottom() const { return Y + H; }
    bool IsEmpty() const { return W <= 0.0f || H <= 0.0f; }
    bool Contains(Point point) const {
        return point.X >= X && point.Y >= Y && point.X < Right() && point.Y < Bottom();
    }
    Rect Inset(float amount) const {
        return {X + amount, Y + amount, W - 2.0f * amount, H - 2.0f * amount};
    }
    bool operator==(const Rect&) const = default;
};

inline Rect IntersectRect(const Rect& a, const Rect& b) {
    const float x = std::max(a.X, b.X);
    const float y = std::max(a.Y, b.Y);
    const float right = std::min(a.Right(), b.Right());
    const float bottom = std::min(a.Bottom(), b.Bottom());
    if (right <= x || bottom <= y) {
        return {};
    }
    return {x, y, right - x, bottom - y};
}

struct Edges {
    float Left = 0.0f;
    float Top = 0.0f;
    float Right = 0.0f;
    float Bottom = 0.0f;

    static constexpr Edges All(float value) { return {value, value, value, value}; }
    float Horizontal() const { return Left + Right; }
    float Vertical() const { return Top + Bottom; }
    bool operator==(const Edges&) const = default;
};

struct UvRect {
    float U0 = 0.0f;
    float V0 = 0.0f;
    float U1 = 0.0f;
    float V1 = 0.0f;
};

} // namespace modusui
