#pragma once

#include "rej/math/matrix4.hpp"

#include <algorithm>
#include <cmath>

namespace rej {

// Camera that circles a target point. Angles are in radians.
class OrbitCamera {
public:
    static constexpr float kMaxPitch = 1.5f; // just short of straight up or down
    static constexpr float kMinDistance = 3.0f;
    static constexpr float kMaxDistance = 30.0f;

    Vector3 target{};
    float fov_y = 1.0f;
    // Limits a game can tighten so a stray swipe cannot lose the scene.
    float min_pitch = -kMaxPitch;
    float max_distance = kMaxDistance;

    void orbit(float yaw_delta, float pitch_delta) {
        if (!std::isfinite(yaw_delta) || !std::isfinite(pitch_delta)) return;
        yaw_ = std::remainder(yaw_ + yaw_delta, 6.2831853f);
        pitch_ = std::clamp(pitch_ + pitch_delta, min_pitch, kMaxPitch);
    }

    // factor > 1 moves closer, factor < 1 moves away.
    void zoom(float factor) {
        if (!std::isfinite(factor) || factor <= 0.0f) return;
        distance_ = std::clamp(distance_ / factor, kMinDistance, max_distance);
    }

    float yaw() const { return yaw_; }
    float pitch() const { return pitch_; }
    float distance() const { return distance_; }

    Vector3 position() const {
        const float flat = std::cos(pitch_) * distance_;
        return target + Vector3{flat * std::sin(yaw_), std::sin(pitch_) * distance_,
                                flat * std::cos(yaw_)};
    }

    Matrix4 view() const { return Matrix4::look_at(position(), target, {0, 1, 0}); }

    // Keeps the scene visible on tall (portrait) screens by widening the vertical angle.
    Matrix4 projection(float aspect) const {
        const float fov = aspect < 1.0f
            ? 2.0f * std::atan(std::tan(fov_y * 0.5f) / aspect)
            : fov_y;
        return Matrix4::perspective(fov, aspect, 0.1f, 100.0f);
    }

private:
    float yaw_ = 0.6f;
    float pitch_ = 0.4f;
    float distance_ = 9.0f;
};

} // namespace rej
