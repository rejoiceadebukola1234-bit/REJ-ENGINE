#pragma once

#include "rej/world/scene.hpp"

#include <cstddef>
#include <string>

// Floor, spinning centre cube, and four smaller cubes circling it.
inline void build_demo_scene(rej::Scene& scene, std::size_t cube) {
    rej::GameObject& floor = scene.create("floor");
    floor.mesh = cube;
    floor.position = {0, -2, 0};
    floor.scale = {5, 0.1f, 5};
    floor.material = {{0.30f, 0.32f, 0.36f}};

    rej::GameObject& centre = scene.create("centre");
    centre.mesh = cube;
    centre.material = {{0.15f, 0.55f, 1.00f}};
    centre.on_update = [t = 0.0f](rej::GameObject& self, float dt) mutable {
        t += dt;
        self.rotation = rej::Quaternion::from_axis_angle({0, 1, 0}, t) *
                        rej::Quaternion::from_axis_angle({1, 0, 0}, t * 0.6f);
    };

    const rej::Vector3 colors[] = {
        {0.90f, 0.30f, 0.25f}, {0.95f, 0.65f, 0.20f}, {0.25f, 0.75f, 0.40f}, {0.70f, 0.40f, 0.90f}};
    for (int i = 0; i < 4; ++i) {
        rej::GameObject& moon = scene.create("moon" + std::to_string(i));
        moon.mesh = cube;
        moon.scale = {0.5f, 0.5f, 0.5f};
        moon.material = {colors[i]};
        moon.on_update = [angle = i * 1.5707963f](rej::GameObject& self, float dt) mutable {
            angle += dt * 0.5f;
            self.rotation = rej::Quaternion::from_axis_angle({0, 1, 0}, angle);
            self.position = self.rotation.rotate({3.2f, -1.4f, 0});
        };
        moon.on_update(moon, 0.0f); // place it before the first frame
    }
}
