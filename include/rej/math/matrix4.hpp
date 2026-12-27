#pragma once

#include "rej/math/vector3.hpp"
#include "rej/math/vector4.hpp"

#include <cmath>

namespace rej {

// Column-major, column vectors (M * v), right-handed, clip depth 0..1 (WebGPU).
struct Matrix4 {
    Vector4 columns[4]{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};

    constexpr Vector4 operator*(Vector4 v) const {
        return columns[0] * v.x + columns[1] * v.y + columns[2] * v.z + columns[3] * v.w;
    }

    constexpr Matrix4 operator*(const Matrix4& o) const {
        Matrix4 r;
        for (int i = 0; i < 4; ++i) r.columns[i] = *this * o.columns[i];
        return r;
    }

    static constexpr Matrix4 translation(Vector3 t) {
        Matrix4 m;
        m.columns[3] = {t.x, t.y, t.z, 1};
        return m;
    }

    static constexpr Matrix4 scale(Vector3 s) {
        Matrix4 m;
        m.columns[0].x = s.x;
        m.columns[1].y = s.y;
        m.columns[2].z = s.z;
        return m;
    }

    // Requires aspect > 0, 0 < near_z < far_z.
    static Matrix4 perspective(float fov_y_radians, float aspect, float near_z, float far_z) {
        const float f = 1.0f / std::tan(fov_y_radians * 0.5f);
        Matrix4 m;
        m.columns[0] = {f / aspect, 0, 0, 0};
        m.columns[1] = {0, f, 0, 0};
        m.columns[2] = {0, 0, far_z / (near_z - far_z), -1};
        m.columns[3] = {0, 0, near_z * far_z / (near_z - far_z), 0};
        return m;
    }

    // Requires eye != target and up not parallel to the view direction.
    static Matrix4 look_at(Vector3 eye, Vector3 target, Vector3 up) {
        const Vector3 f = normalize(target - eye);
        const Vector3 r = normalize(cross(f, up));
        const Vector3 u = cross(r, f);
        Matrix4 m;
        m.columns[0] = {r.x, u.x, -f.x, 0};
        m.columns[1] = {r.y, u.y, -f.y, 0};
        m.columns[2] = {r.z, u.z, -f.z, 0};
        m.columns[3] = {-dot(r, eye), -dot(u, eye), dot(f, eye), 1};
        return m;
    }
};

} // namespace rej
