#pragma once

#include "rej/graphics/material.hpp"
#include "rej/math/quaternion.hpp"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>

namespace rej {

// One thing in a scene: where it is, how it looks and how it behaves.
class GameObject {
public:
    using Behaviour = std::function<void(GameObject&, float delta_seconds)>;

    explicit GameObject(std::string name) : name_(std::move(name)) {}

    const std::string& name() const { return name_; }

    Vector3 position{0.0f, 0.0f, 0.0f};
    Quaternion rotation{};
    Vector3 scale{1.0f, 1.0f, 1.0f};
    std::optional<std::size_t> mesh; // empty means nothing is drawn
    Material material{};
    Behaviour on_update; // optional

    Matrix4 model() const {
        return Matrix4::translation(position) * rotation.to_matrix() * Matrix4::scale(scale);
    }

    // The object is removed at the end of the current or next Scene::update().
    void destroy() { destroyed_ = true; }
    bool destroyed() const { return destroyed_; }

private:
    std::string name_;
    bool destroyed_ = false;
};

} // namespace rej
