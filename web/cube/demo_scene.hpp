#pragma once

#include "rej/physics/collision.hpp"
#include "rej/world/scene.hpp"

#include <algorithm>
#include <cstddef>
#include <string>

// Floor, spinning centre cube, and four smaller cubes circling it.
// `move` is the direction the player wants to go; it must outlive the scene.
inline void build_demo_scene(rej::Scene& scene, std::size_t cube, const rej::Vector3& move) {
    rej::GameObject& player = scene.create("player");
    player.mesh = cube;
    player.position = {0, -1.5f, 4};
    player.scale = {0.4f, 0.4f, 0.4f};
    player.material = {{0.95f, 0.95f, 0.95f}};
    player.on_update = [&move](rej::GameObject& self, float dt) {
        const rej::Vector3 direction = length(move) > 1.0f ? normalize(move) : move;
        self.position = self.position + direction * (4.0f * dt);
        // Stay on the floor, which reaches 5 units each way.
        self.position.x = std::clamp(self.position.x, -4.6f, 4.6f);
        self.position.z = std::clamp(self.position.z, -4.6f, 4.6f);
    };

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

    // Created last, so it runs after everything has moved.
    scene.create("collisions").on_update = [&scene, &player](rej::GameObject&, float) {
        rej::push_out(player.position, 0.48f, scene.find("centre")->position, 1.25f);
        for (int i = 0; i < 4; ++i)
            rej::push_out(player.position, 0.48f,
                          scene.find("moon" + std::to_string(i))->position, 0.6f);
    };
}
