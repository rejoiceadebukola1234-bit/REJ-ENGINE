#pragma once

#include "rej/world/game_object.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace rej {

// Owns game objects. References stay valid until the object is removed.
class Scene {
public:
    GameObject& create(std::string name) {
        objects_.push_back(std::make_unique<GameObject>(std::move(name)));
        return *objects_.back();
    }

    // First live object with this name, or nullptr.
    GameObject* find(const std::string& name) {
        for (auto& object : objects_)
            if (!object->destroyed() && object->name() == name) return object.get();
        return nullptr;
    }

    std::size_t size() const { return objects_.size(); }

    void update(float delta_seconds) {
        // Objects created during this update start on the next one.
        const std::size_t count = objects_.size();
        for (std::size_t i = 0; i < count; ++i) {
            GameObject& object = *objects_[i];
            if (!object.destroyed() && object.on_update)
                object.on_update(object, delta_seconds);
        }
        objects_.erase(std::remove_if(objects_.begin(), objects_.end(),
                                      [](const auto& o) { return o->destroyed(); }),
                       objects_.end());
    }

    // Works with any renderer that has draw(mesh, model, material).
    template <typename Renderer>
    void render(Renderer& renderer) const {
        for (const auto& object : objects_)
            if (!object->destroyed() && object->mesh)
                renderer.draw(*object->mesh, object->model(), object->material);
    }

private:
    std::vector<std::unique_ptr<GameObject>> objects_;
};

} // namespace rej
