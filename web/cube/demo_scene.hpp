#pragma once

#include "rej/physics/collision.hpp"
#include "rej/world/scene.hpp"

#include <algorithm>
#include <cstddef>
#include <string>

// Floor, spinning centre cube, and four smaller cubes circling it.
constexpr int kCoinCount = 5;

// Input and progress shared with the page. It must outlive the scene.
struct DemoState {
    rej::Vector3 move; // direction the player wants to go
    bool jump = false; // set on a press, cleared by the player
    int score = 0;
};

inline void build_demo_scene(rej::Scene& scene, std::size_t cube, DemoState& state) {
    rej::GameObject& player = scene.create("player");
    player.mesh = cube;
    player.position = {0, -1.5f, 4};
    player.scale = {0.4f, 0.4f, 0.4f};
    player.material = {{0.95f, 0.95f, 0.95f}};
    player.on_update = [&state, rise = 0.0f](rej::GameObject& self, float dt) mutable {
        constexpr float ground = -1.5f;
        if (state.jump && self.position.y <= ground) rise = 7.0f;
        state.jump = false;
        rise -= 15.0f * dt; // gravity
        self.position.y += rise * dt;
        if (self.position.y <= ground) {
            self.position.y = ground;
            rise = 0.0f;
        }
        const rej::Vector3& move = state.move;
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

    // Gold cubes to collect. The last two float, so they need a jump.
    const rej::Vector3 spots[kCoinCount] = {
        {4, -1.5f, 4}, {-4, -1.5f, 4}, {-4, -1.5f, -4}, {4, -0.2f, -4}, {0, -0.2f, -2.2f}};
    for (const rej::Vector3& spot : spots) {
        rej::GameObject& coin = scene.create("coin");
        coin.mesh = cube;
        coin.position = spot;
        coin.scale = {0.2f, 0.2f, 0.2f};
        coin.material = {{1.0f, 0.85f, 0.10f}};
        coin.on_update = [&state, &player, angle = 0.0f](rej::GameObject& self, float dt) mutable {
            angle += dt * 3.0f;
            self.rotation = rej::Quaternion::from_axis_angle({0, 1, 0}, angle);
            if (length(player.position - self.position) < 0.65f) {
                ++state.score;
                self.destroy();
            }
        };
    }

    // A dark red cube that chases you. Touching it sends you back to the start.
    rej::GameObject& chaser = scene.create("chaser");
    chaser.mesh = cube;
    chaser.position = {0, -1.5f, -4.2f};
    chaser.scale = {0.4f, 0.4f, 0.4f};
    chaser.material = {{0.60f, 0.02f, 0.02f}};
    chaser.on_update = [&player, wait = 3.0f](rej::GameObject& self, float dt) mutable {
        if (wait > 0.0f) { // head start for the player
            wait -= dt;
            return;
        }
        rej::Vector3 toward = player.position - self.position;
        toward.y = 0;
        self.position = self.position + normalize(toward) * std::min(1.6f * dt, length(toward));
        rej::push_out(self.position, 0.48f, {0, 0, 0}, 1.25f); // go around the centre cube
        if (length(player.position - self.position) < 0.75f) {
            player.position = {0, -1.5f, 4};
            self.position = {0, -1.5f, -4.2f};
            wait = 2.0f;
        }
    };

    // Created last, so it runs after everything has moved.
    scene.create("collisions").on_update = [&scene, &player](rej::GameObject&, float) {
        rej::push_out(player.position, 0.48f, scene.find("centre")->position, 1.25f);
        if (player.position.y > -0.5f) return; // high enough to clear the small cubes
        for (int i = 0; i < 4; ++i)
            rej::push_out(player.position, 0.48f,
                          scene.find("moon" + std::to_string(i))->position, 0.6f);
    };
}
