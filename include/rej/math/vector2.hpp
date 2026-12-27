#pragma once

#include <cmath>

namespace rej {

struct Vector2 {
    float x = 0.0f, y = 0.0f;

    constexpr Vector2 operator+(Vector2 o) const { return {x + o.x, y + o.y}; }
    constexpr Vector2 operator-(Vector2 o) const { return {x - o.x, y - o.y}; }
    constexpr Vector2 operator*(float s) const { return {x * s, y * s}; }
    constexpr bool operator==(const Vector2&) const = default;
};

constexpr float dot(Vector2 a, Vector2 b) { return a.x * b.x + a.y * b.y; }
inline float length(Vector2 v) { return std::sqrt(dot(v, v)); }

// A zero-length vector normalizes to zero instead of NaN.
inline Vector2 normalize(Vector2 v) {
    const float len = length(v);
    return len > 0.0f ? v * (1.0f / len) : Vector2{};
}

} // namespace rej
