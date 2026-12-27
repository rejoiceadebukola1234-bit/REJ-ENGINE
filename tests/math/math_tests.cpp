#include "check.hpp"
#include "rej/math/matrix4.hpp"
#include "rej/math/quaternion.hpp"
#include "rej/math/vector2.hpp"

using namespace rej;

int main() {
    CHECK((cross({1, 0, 0}, {0, 1, 0}) == Vector3{0, 0, 1}));
    CHECK(near(length(Vector2{3, 4}), 5));
    CHECK(normalize(Vector3{}) == Vector3{});

    // Scale applies first, then translation.
    const Matrix4 m = Matrix4::translation({1, 2, 3}) * Matrix4::scale({2, 2, 2});
    CHECK((m * Vector4{1, 1, 1, 1} == Vector4{3, 4, 5, 1}));

    // 90 degrees about +Y sends +X to -Z.
    const Quaternion q = Quaternion::from_axis_angle({0, 1, 0}, 1.5707963f);
    const Vector3 r = q.rotate({1, 0, 0});
    CHECK(near(r.x, 0) && near(r.y, 0) && near(r.z, -1));
    const Vector4 rm = q.to_matrix() * Vector4{1, 0, 0, 0};
    CHECK(near(rm.x, r.x) && near(rm.z, r.z));
    CHECK(near((q * q).rotate({1, 0, 0}).x, -1));

    // Near plane maps to depth 0, far plane to depth 1.
    const Matrix4 p = Matrix4::perspective(1.0f, 16.0f / 9.0f, 0.1f, 100.0f);
    const Vector4 n = p * Vector4{0, 0, -0.1f, 1};
    const Vector4 f = p * Vector4{0, 0, -100.0f, 1};
    CHECK(near(n.z / n.w, 0));
    CHECK(near(f.z / f.w, 1));

    // The target lands straight ahead on -Z in view space.
    const Matrix4 v = Matrix4::look_at({0, 0, 5}, {0, 0, 0}, {0, 1, 0});
    const Vector4 t = v * Vector4{0, 0, 0, 1};
    CHECK(near(t.x, 0) && near(t.y, 0) && near(t.z, -5));

    return failures == 0 ? 0 : 1;
}
