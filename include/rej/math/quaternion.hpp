#pragma once

#include "rej/math/matrix4.hpp"

#include <cmath>

namespace rej {

// Unit quaternion rotation. Default is identity.
struct Quaternion {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;

    static Quaternion from_axis_angle(Vector3 axis, float radians) {
        const Vector3 a = normalize(axis) * std::sin(radians * 0.5f);
        return {a.x, a.y, a.z, std::cos(radians * 0.5f)};
    }

    // a * b applies b first, then a.
    constexpr Quaternion operator*(Quaternion b) const {
        return {w * b.x + x * b.w + y * b.z - z * b.y,
                w * b.y - x * b.z + y * b.w + z * b.x,
                w * b.z + x * b.y - y * b.x + z * b.w,
                w * b.w - x * b.x - y * b.y - z * b.z};
    }

    constexpr Vector3 rotate(Vector3 v) const {
        const Vector3 q{x, y, z};
        const Vector3 t = cross(q, v) * 2.0f;
        return v + t * w + cross(q, t);
    }

    constexpr Matrix4 to_matrix() const {
        const Vector3 cx = rotate({1, 0, 0}), cy = rotate({0, 1, 0}), cz = rotate({0, 0, 1});
        Matrix4 m;
        m.columns[0] = {cx.x, cx.y, cx.z, 0};
        m.columns[1] = {cy.x, cy.y, cy.z, 0};
        m.columns[2] = {cz.x, cz.y, cz.z, 0};
        return m;
    }
};

} // namespace rej
