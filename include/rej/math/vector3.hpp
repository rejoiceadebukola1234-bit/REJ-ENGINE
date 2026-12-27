#pragma once

#include <cmath>

namespace rej {

struct Vector3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;

    constexpr Vector3 operator+(Vector3 o) const { return {x + o.x, y + o.y, z + o.z}; }
    constexpr Vector3 operator-(Vector3 o) const { return {x - o.x, y - o.y, z - o.z}; }
    constexpr Vector3 operator-() const { return {-x, -y, -z}; }
    constexpr Vector3 operator*(float s) const { return {x * s, y * s, z * s}; }
    constexpr bool operator==(const Vector3&) const = default;
};

constexpr float dot(Vector3 a, Vector3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

constexpr Vector3 cross(Vector3 a, Vector3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline float length(Vector3 v) { return std::sqrt(dot(v, v)); }

// A zero-length vector normalizes to zero instead of NaN.
inline Vector3 normalize(Vector3 v) {
    const float len = length(v);
    return len > 0.0f ? v * (1.0f / len) : Vector3{};
}

} // namespace rej
