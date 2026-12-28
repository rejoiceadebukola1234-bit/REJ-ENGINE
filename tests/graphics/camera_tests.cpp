#include "check.hpp"
#include "rej/graphics/camera.hpp"
#include "rej/graphics/mesh.hpp"

#include <limits>

using namespace rej;

int main() {
    OrbitCamera camera;

    // Orbiting keeps the distance, and pitch stops before the poles.
    camera.orbit(1.0f, 100.0f);
    CHECK(near(camera.pitch(), OrbitCamera::kMaxPitch));
    CHECK(near(length(camera.position() - camera.target), camera.distance()));

    camera.zoom(1000.0f);
    CHECK(near(camera.distance(), OrbitCamera::kMinDistance));
    camera.zoom(0.001f);
    CHECK(near(camera.distance(), OrbitCamera::kMaxDistance));

    // Bad input is ignored.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float yaw = camera.yaw();
    camera.orbit(nan, 0);
    camera.zoom(0);
    camera.zoom(nan);
    CHECK(camera.yaw() == yaw);
    CHECK(near(camera.distance(), OrbitCamera::kMaxDistance));

    // The target stays straight ahead.
    const Vector4 t = camera.view() * Vector4{0, 0, 0, 1};
    CHECK(near(t.x, 0) && near(t.y, 0) && t.z < 0);

    // A game can tighten the limits.
    OrbitCamera limited;
    limited.min_pitch = 0.35f;
    limited.max_distance = 18.0f;
    limited.orbit(0, -100.0f);
    limited.zoom(0.001f);
    CHECK(near(limited.pitch(), 0.35f));
    CHECK(near(limited.distance(), 18.0f));

    // The game's starting view shows all four floor corners, tall screen or wide.
    OrbitCamera start;
    start.zoom(0.75f);
    start.orbit(-0.6f, 0.45f);
    for (const float aspect : {0.45f, 0.6f, 1.0f, 1.8f}) {
        const Matrix4 vp = start.projection(aspect) * start.view();
        for (const float x : {-5.0f, 5.0f})
            for (const float z : {-5.0f, 5.0f}) {
                const Vector4 p = vp * Vector4{x, -1.9f, z, 1};
                CHECK(p.w > 0 && std::fabs(p.x / p.w) <= 1 && std::fabs(p.y / p.w) <= 1);
            }
    }

    // Every cube triangle faces outward.
    const MeshData cube = make_cube();
    CHECK(cube.size() == 36);
    for (std::size_t i = 0; i < cube.size(); i += 3) {
        const Vector3 n = cross(cube[i + 1].position - cube[i].position,
                                cube[i + 2].position - cube[i].position);
        CHECK(dot(n, cube[i].normal) > 0);
    }

    return failures == 0 ? 0 : 1;
}
