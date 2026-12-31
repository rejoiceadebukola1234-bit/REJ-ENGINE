#pragma once

#include "rej/graphics/camera.hpp"
#include "rej/graphics/mesh.hpp"
#include "rej/world/scene.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// The editor's scene model and rules. No browser or GPU code, so it can be tested natively.

enum class Shape { Cube = 0, Sphere = 1 };
enum class Role { Still = 0, Spin = 1, Player = 2, Chaser = 3 };

// One object as the user edits it. Angles are in degrees.
struct Item {
    Shape shape = Shape::Cube;
    Role role = Role::Still;
    rej::Vector3 position{};
    rej::Vector3 angles{};
    rej::Vector3 scale{0.5f, 0.5f, 0.5f};
    rej::Vector3 color{0.8f, 0.8f, 0.8f};
    bool solid = true; // blocks the player and chasers
};

struct PlayInput {
    rej::Vector3 move;
    bool jump = false;
};

inline rej::Quaternion to_rotation(rej::Vector3 degrees) {
    constexpr float k = 0.01745329252f;
    return rej::Quaternion::from_axis_angle({0, 1, 0}, degrees.y * k) *
           rej::Quaternion::from_axis_angle({1, 0, 0}, degrees.x * k) *
           rej::Quaternion::from_axis_angle({0, 0, 1}, degrees.z * k);
}

// Sphere of radius 1, counter-clockwise when seen from outside.
inline rej::MeshData make_sphere(int slices = 24, int stacks = 16) {
    constexpr float pi = 3.14159265f;
    const auto point = [&](int i, int j) {
        const float p = 2.0f * pi * i / slices;
        const float t = pi * j / stacks - pi / 2.0f;
        const rej::Vector3 v{std::cos(t) * std::cos(p), std::sin(t), -std::cos(t) * std::sin(p)};
        return rej::Vertex{v, v};
    };
    rej::MeshData out;
    for (int j = 0; j < stacks; ++j)
        for (int i = 0; i < slices; ++i)
            for (const auto& [di, dj] : {std::pair{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}})
                out.push_back(point(i + di, j + dj));
    return out;
}

// Distance along the ray to the item, or a negative number if it misses.
inline float hit(const Item& item, rej::Vector3 origin, rej::Vector3 direction) {
    const rej::Quaternion q = to_rotation(item.angles);
    const rej::Quaternion back{-q.x, -q.y, -q.z, q.w};
    // Move the ray into the object's own space, where the shape has size 1.
    const auto local = [&](rej::Vector3 v) {
        v = back.rotate(v);
        const auto safe = [](float s) { return std::fabs(s) < 1e-4f ? 1e-4f : s; };
        return rej::Vector3{v.x / safe(item.scale.x), v.y / safe(item.scale.y),
                            v.z / safe(item.scale.z)};
    };
    const rej::Vector3 o = local(origin - item.position), d = local(direction);
    if (item.shape == Shape::Sphere) {
        const float a = dot(d, d), b = dot(o, d), c = dot(o, o) - 1.0f;
        const float root = b * b - a * c;
        return root < 0.0f || a == 0.0f ? -1.0f : (-b - std::sqrt(root)) / a;
    }
    float near_t = 0.0f, far_t = std::numeric_limits<float>::max();
    const float os[] = {o.x, o.y, o.z}, ds[] = {d.x, d.y, d.z};
    for (int axis = 0; axis < 3; ++axis) {
        if (std::fabs(ds[axis]) < 1e-8f) {
            if (std::fabs(os[axis]) > 1.0f) return -1.0f;
            continue;
        }
        float a = (-1.0f - os[axis]) / ds[axis], b = (1.0f - os[axis]) / ds[axis];
        if (a > b) std::swap(a, b);
        near_t = std::max(near_t, a);
        far_t = std::min(far_t, b);
        if (near_t > far_t) return -1.0f;
    }
    return near_t;
}

// Direction from the camera through a screen point (-1 to 1, up is positive).
inline rej::Vector3 screen_ray(const rej::OrbitCamera& camera, float aspect, float x, float y) {
    const rej::Matrix4 projection = camera.projection(aspect);
    const rej::Vector3 forward = normalize(camera.target - camera.position());
    const rej::Vector3 right = normalize(cross(forward, {0, 1, 0}));
    const rej::Vector3 up = cross(right, forward);
    return forward + right * (x / projection.columns[0].x) +
           up * (y / projection.columns[1].y);
}

// Where a screen point lands on the level plane at `height`. False if it misses.
inline bool on_ground(const rej::OrbitCamera& camera, float aspect, float x, float y,
                      float height, rej::Vector3& out) {
    const rej::Vector3 origin = camera.position();
    const rej::Vector3 direction = screen_ray(camera, aspect, x, y);
    if (std::fabs(direction.y) < 1e-4f) return false;
    const float t = (height - origin.y) / direction.y;
    if (t <= 0.0f || t > 100.0f) return false; // behind the camera, or near the horizon
    out = origin + direction * t;
    return true;
}

// Index of the nearest item under a screen point, or -1.
inline int pick(const std::vector<Item>& items, const rej::OrbitCamera& camera, float aspect,
                float x, float y) {
    const rej::Vector3 origin = camera.position();
    const rej::Vector3 direction = screen_ray(camera, aspect, x, y);
    int best = -1;
    float nearest = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i < items.size(); ++i) {
        const float t = hit(items[i], origin, direction);
        if (t >= 0.0f && t < nearest) {
            nearest = t;
            best = static_cast<int>(i);
        }
    }
    return best;
}

// An upright box used for collisions.
struct Box {
    rej::Vector3 centre, half;
};

// The smallest upright box around a turned object. Spheres are treated as boxes.
inline Box bounds(const Item& item) {
    const rej::Quaternion q = to_rotation(item.angles);
    const rej::Vector3 x = q.rotate({item.scale.x, 0, 0}), y = q.rotate({0, item.scale.y, 0}),
                       z = q.rotate({0, 0, item.scale.z});
    return {item.position,
            {std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x),
             std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
             std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z)}};
}

// Something that falls and cannot pass through solid boxes.
struct Body {
    rej::Vector3 half;
    float rise = 0.0f;
    bool grounded = false;

    // `walk` is the wanted horizontal velocity.
    void step(rej::Vector3& position, rej::Vector3 walk, float dt,
              const std::vector<Box>& solids) {
        rise = std::max(rise - 15.0f * dt, -20.0f);
        grounded = false;
        // One axis at a time, so it slides along walls. Height goes first.
        slide(position, &rej::Vector3::y, rise * dt, solids);
        slide(position, &rej::Vector3::x, walk.x * dt, solids);
        slide(position, &rej::Vector3::z, walk.z * dt, solids);
    }

private:
    void slide(rej::Vector3& position, float rej::Vector3::* axis, float amount,
               const std::vector<Box>& solids) {
        if (amount == 0.0f) return;
        position.*axis += amount;
        for (const Box& box : solids) {
            const rej::Vector3 gap = position - box.centre, reach = half + box.half;
            constexpr float skin = 1e-4f; // touching is not overlapping
            if (std::fabs(gap.x) >= reach.x - skin || std::fabs(gap.y) >= reach.y - skin ||
                std::fabs(gap.z) >= reach.z - skin)
                continue;
            position.*axis = box.centre.*axis + (amount > 0.0f ? -reach.*axis : reach.*axis);
            if (axis == &rej::Vector3::y) {
                grounded = amount < 0.0f;
                rise = 0.0f;
            }
        }
    }
};

// Small fixed steps stop fast objects from passing through thin floors.
constexpr float kPhysicsStep = 1.0f / 120.0f;
constexpr float kFallLimit = -15.0f; // below this, go back to the start

// Build the running game from the edited items. `input` must outlive the scene.
inline void build_play_scene(rej::Scene& scene, const std::vector<Item>& items,
                             std::size_t cube, std::size_t sphere, PlayInput& input) {
    auto solids = std::make_shared<std::vector<Box>>();
    for (const Item& item : items)
        if (item.solid && (item.role == Role::Still || item.role == Role::Spin))
            solids->push_back(bounds(item));

    rej::GameObject* player = nullptr;
    std::vector<std::pair<rej::GameObject*, std::size_t>> chasers;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const Item& item = items[i];
        rej::GameObject& object = scene.create("item" + std::to_string(i));
        object.mesh = item.shape == Shape::Sphere ? sphere : cube;
        object.position = item.position;
        object.rotation = to_rotation(item.angles);
        object.scale = item.scale;
        object.material = {item.color};
        if (item.role == Role::Spin)
            object.on_update = [t = 0.0f, base = object.rotation](rej::GameObject& self,
                                                                 float dt) mutable {
                t += dt;
                self.rotation = rej::Quaternion::from_axis_angle({0, 1, 0}, t * 1.5f) * base;
            };
        if (item.role == Role::Player) {
            player = &object;
            object.on_update = [&input, solids, start = item.position,
                                body = Body{bounds(item).half}](rej::GameObject& self,
                                                                float dt) mutable {
                const rej::Vector3 move =
                    length(input.move) > 1.0f ? normalize(input.move) : input.move;
                for (float left = dt; left > 0.0f; left -= kPhysicsStep) {
                    if (input.jump && body.grounded) {
                        body.rise = 7.0f;
                        input.jump = false;
                    }
                    body.step(self.position, move * 4.0f, std::min(left, kPhysicsStep), *solids);
                }
                if (self.position.y < kFallLimit) {
                    self.position = start;
                    body.rise = 0.0f;
                }
            };
        }
        if (item.role == Role::Chaser) chasers.push_back({&object, i});
    }
    // Added after the loop, because the player may come after a chaser in the list.
    if (player)
        for (const auto& [chaser, index] : chasers)
            chaser->on_update = [player, solids, start = items[index].position,
                                 body = Body{bounds(items[index]).half}](rej::GameObject& self,
                                                                         float dt) mutable {
                for (float left = dt; left > 0.0f; left -= kPhysicsStep) {
                    const float step = std::min(left, kPhysicsStep);
                    rej::Vector3 toward = player->position - self.position;
                    toward.y = 0;
                    const float speed = std::min(2.0f, length(toward) / step);
                    body.step(self.position, normalize(toward) * speed, step, *solids);
                }
                if (length(player->position - self.position) < 0.7f ||
                    self.position.y < kFallLimit) {
                    self.position = start;
                    body.rise = 0.0f;
                }
            };
}
