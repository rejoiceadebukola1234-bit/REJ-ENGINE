#pragma once

#include "rej/math/vector3.hpp"

#include <vector>

namespace rej {

struct Vertex {
    Vector3 position, normal;
};

// Triangle list, counter-clockwise when seen from outside.
using MeshData = std::vector<Vertex>;

// Cube from -1 to 1 on every axis.
inline MeshData make_cube() {
    struct Face { Vector3 normal, u, v; }; // cross(u, v) == normal
    const Face faces[] = {
        {{1, 0, 0}, {0, 0, -1}, {0, 1, 0}},  {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}},
        {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}},  {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}},
        {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}},   {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}},
    };
    const float corners[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};

    MeshData vertices;
    for (const Face& f : faces)
        for (const auto& c : corners)
            vertices.push_back({f.normal + f.u * c[0] + f.v * c[1], f.normal});
    return vertices;
}

} // namespace rej
