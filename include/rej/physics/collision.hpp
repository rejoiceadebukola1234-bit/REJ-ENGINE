#pragma once

#include "rej/math/vector3.hpp"

#include <cmath>

namespace rej {

// Circle collision on the floor plane (x and z); height is ignored.
// Moves `position` out of the obstacle and returns true if they overlapped.
inline bool push_out(Vector3& position, float radius, Vector3 obstacle, float obstacle_radius) {
    const float x = position.x - obstacle.x;
    const float z = position.z - obstacle.z;
    const float reach = radius + obstacle_radius;
    const float distance = std::sqrt(x * x + z * z);
    if (distance >= reach) return false;

    // Exactly on top of each other: any direction will do.
    const float nx = distance > 0.0f ? x / distance : 1.0f;
    const float nz = distance > 0.0f ? z / distance : 0.0f;
    position.x = obstacle.x + nx * reach;
    position.z = obstacle.z + nz * reach;
    return true;
}

} // namespace rej
