#pragma once

#include "rej/physics/collision.hpp"
#include "rej/world/scene.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

constexpr int kCoinCount = 5;
constexpr int kLevelCount = 5;
constexpr int kStartLives = 3;
constexpr int kMaxLives = 5;

enum class Status { Playing = 0, Won = 1, Lost = 2 };

// Input and progress shared with the page. It must outlive the scene.
struct DemoState {
    rej::Vector3 move; // direction the player wants to go
    bool jump = false; // set on a press, cleared by the player
    bool paused = false;
    int score = 0;     // coins collected in this level
    int level = 1;
    int lives = kStartLives;
    float boost = 0.0f; // seconds of extra speed left
    
    bool shield = false; // blocks one catch
    float magnet = 0.0f; // seconds of pulling gold left
    float pace = 1.0f; // chaser speed, set by the difficulty
    int points = 0;
    Status status = Status::Playing;
    float chaser_wait = 3.0f; // head start left for the player
};

inline const rej::Vector3 kPlayerStart{0, -1.5f, 4};
inline const rej::Vector3 kChaserStart{0, -1.5f, -4.2f};

inline void spawn_coins(rej::Scene& scene, std::size_t cube, DemoState& state,
                        const rej::GameObject& player) {
    // The last two float, so they need a jump.
    const rej::Vector3 spots[kCoinCount] = {
        {4, -1.5f, 4}, {-4, -1.5f, 4}, {-4, -1.5f, -4}, {4, -0.2f, -4}, {0, -0.2f, -2.2f}};
    for (const rej::Vector3& spot : spots) {
        rej::GameObject& coin = scene.create("coin");
        coin.mesh = cube;
        coin.position = spot;
        coin.scale = {0.25f, 0.25f, 0.25f};
        coin.material = {{1.0f, 0.85f, 0.10f}};
        coin.on_update = [&state, &player, angle = 0.0f](rej::GameObject& self, float dt) mutable {
            angle += dt * 3.0f;
            if (state.level >= 3) // the gold starts circling the arena
                self.position = rej::Quaternion::from_axis_angle({0, 1, 0}, dt * 0.15f)
                                    .rotate(self.position);
            const float size = 0.25f + 0.04f * std::sin(angle * 2.0f);
            self.scale = {size, size, size};
            self.rotation = rej::Quaternion::from_axis_angle({0, 1, 0}, angle);
            const rej::Vector3 pull = player.position - self.position;
            if (state.magnet > 0.0f)
                self.position = self.position + normalize(pull) * std::min(3.0f * dt, length(pull));
            if (length(player.position - self.position) < 0.7f) {
                ++state.score;
                state.points += 100;
                self.destroy();
            }
        };
    }
}

// A light blue cube that makes you faster for a few seconds.
inline void spawn_boost(rej::Scene& scene, std::size_t cube, DemoState& state,
                        const rej::GameObject& player) {
    if (scene.find("boost")) return;
    rej::GameObject& boost = scene.create("boost");
    boost.mesh = cube;
    boost.position = {-2.5f, -1.5f, 2.5f};
    boost.scale = {0.3f, 0.3f, 0.3f};
    boost.material = {{0.10f, 0.95f, 0.95f}};
    boost.on_update = [&state, &player](rej::GameObject& self, float) {
        if (length(player.position - self.position) < 0.7f) {
            state.boost = 5.0f;
            self.destroy();
        }
    };
}

// A floating pink cube that gives back a life. Jump to reach it.
inline void spawn_heart(rej::Scene& scene, std::size_t cube, DemoState& state,
                        const rej::GameObject& player) {
    if (scene.find("heart")) return;
    rej::GameObject& heart = scene.create("heart");
    heart.mesh = cube;
    heart.position = {2.5f, -0.2f, 2.5f};
    heart.scale = {0.3f, 0.3f, 0.3f};
    heart.material = {{1.0f, 0.35f, 0.65f}};
    heart.on_update = [&state, &player](rej::GameObject& self, float) {
        if (length(player.position - self.position) < 0.7f) {
            state.lives = std::min(state.lives + 1, kMaxLives);
            self.destroy();
        }
    };
}

inline void spawn_freeze(rej::Scene& scene, std::size_t cube, DemoState& state,
                    const rej::GameObject& player) {
    if (scene.find("freeze")) return;
    rej::GameObject& item = scene.create("freeze");
    item.mesh = cube;
    item.position = {4, -1.5f, 0};
    item.scale = {0.3f, 0.3f, 0.3f};
    item.material = {{0.75f, 0.85f, 1.0f}};
    item.on_update = [&state, &player](rej::GameObject& self, float) {
        if (length(player.position - self.position) < 0.7f) {
            state.chaser_wait = 4.0f;
            self.destroy();
        }
    };
}

inline void spawn_shield(rej::Scene& scene, std::size_t cube, DemoState& state,
                    const rej::GameObject& player) {
    if (scene.find("shield")) return;
    rej::GameObject& item = scene.create("shield");
    item.mesh = cube;
    item.position = {2.5f, -1.5f, -2.5f};
    item.scale = {0.3f, 0.3f, 0.3f};
    item.material = {{0.20f, 0.35f, 0.90f}};
    item.on_update = [&state, &player](rej::GameObject& self, float) {
        if (length(player.position - self.position) < 0.7f) {
            state.shield = true;
            self.destroy();
        }
    };
}

inline void spawn_magnet(rej::Scene& scene, std::size_t cube, DemoState& state,
                    const rej::GameObject& player) {
    if (scene.find("magnet")) return;
    rej::GameObject& item = scene.create("magnet");
    item.mesh = cube;
    item.position = {-2.5f, -1.5f, -2.5f};
    item.scale = {0.3f, 0.3f, 0.3f};
    item.material = {{0.75f, 0.75f, 0.80f}};
    item.on_update = [&state, &player](rej::GameObject& self, float) {
        if (length(player.position - self.position) < 0.7f) {
            state.magnet = 6.0f;
            self.destroy();
        }
    };
}

// A flat dark square on the floor under an object.
inline void add_shadow(rej::Scene& scene, std::size_t cube, const rej::GameObject& owner) {
    rej::GameObject& shadow = scene.create("shadow");
    shadow.mesh = cube;
    shadow.scale = {0.4f, 0.005f, 0.4f};
    shadow.material = {{0.06f, 0.07f, 0.09f}};
    shadow.on_update = [&owner](rej::GameObject& self, float) {
        self.position = {owner.position.x, -1.89f, owner.position.z};
    };
    shadow.on_update(shadow, 0.0f);
}

// The first chaser counts down the head start. `pace` scales its speed.
inline rej::GameObject& add_chaser(rej::Scene& scene, std::size_t cube, DemoState& state,
                                   rej::GameObject& player, const std::string& name,
                                   rej::Vector3 start, float pace) {
    rej::GameObject& chaser = scene.create(name);
    chaser.mesh = cube;
    chaser.position = start;
    chaser.scale = {0.4f, 0.4f, 0.4f};
    chaser.material = {{0.60f, 0.02f, 0.02f}};
    const bool leader = name == "chaser";
    chaser.on_update = [&state, &player, start, pace, leader](rej::GameObject& self, float dt) {
        if (state.chaser_wait > 0.0f) {
            if (leader) state.chaser_wait -= dt;
            return;
        }
        const float speed = (1.2f + 0.5f * static_cast<float>(state.level)) * pace * state.pace;
        const float capped = std::min(speed, 3.6f); // always slower than the player
        rej::Vector3 toward = player.position - self.position;
        toward.y = 0;
        self.material.color = length(toward) < 2.0f ? rej::Vector3{1.0f, 0.05f, 0.05f}
                                                    : rej::Vector3{0.60f, 0.02f, 0.02f};
        self.position = self.position + normalize(toward) * std::min(capped * dt, length(toward));
        rej::push_out(self.position, 0.48f, {0, 0, 0}, 1.25f); // go around the centre cube
        if (length(player.position - self.position) < 0.75f) {
            player.position = kPlayerStart;
            self.position = start;
            state.chaser_wait = 2.0f;
            if (state.shield)
                state.shield = false;
            else if (--state.lives <= 0)
                state.status = Status::Lost;
        }
    };
    return chaser;
}

// Floor, spinning centre cube, circling cubes, player, chaser and coins.
inline void build_demo_scene(rej::Scene& scene, std::size_t cube, DemoState& state) {
    rej::GameObject& player = scene.create("player");
    player.mesh = cube;
    player.position = kPlayerStart;
    player.scale = {0.4f, 0.4f, 0.4f};
    player.material = {{0.95f, 0.95f, 0.95f}};
    player.on_update = [&state, rise = 0.0f, jumps = 0](rej::GameObject& self, float dt) mutable {
        constexpr float ground = -1.5f;
        if (self.position.y <= ground) jumps = 0;
        if (state.jump && jumps < 2) { // a second press jumps again in the air
            rise = 7.0f;
            ++jumps;
        }
        state.jump = false;
        rise -= 15.0f * dt; // gravity
        self.position.y += rise * dt;
        if (self.position.y <= ground) {
            self.position.y = ground;
            rise = 0.0f;
        }
        const rej::Vector3 direction =
            length(state.move) > 1.0f ? normalize(state.move) : state.move;
        self.position = self.position + direction * ((state.boost > 0.0f ? 6.5f : 4.0f) * dt);
        state.boost = std::max(state.boost - dt, 0.0f);
        state.magnet = std::max(state.magnet - dt, 0.0f);
        // Stay on the floor, which reaches 5 units each way.
        self.position.x = std::clamp(self.position.x, -4.6f, 4.6f);
        self.position.z = std::clamp(self.position.z, -4.6f, 4.6f);
    };

    rej::GameObject& floor = scene.create("floor");
    floor.mesh = cube;
    floor.position = {0, -2, 0};
    floor.scale = {5, 0.1f, 5};
    floor.material = {{0.30f, 0.32f, 0.36f}};
    floor.on_update = [&state](rej::GameObject& self, float) { // each level has its own floor
        if (state.level == 2) self.material = {{0.22f, 0.34f, 0.28f}};
        if (state.level == 3) self.material = {{0.36f, 0.24f, 0.30f}};
        if (state.level == 4) self.material = {{0.36f, 0.30f, 0.18f}};
        if (state.level == 5) self.material = {{0.20f, 0.20f, 0.20f}};
    };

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

    // A dark red cube that chases you. Each level makes it faster.
    rej::GameObject& chaser =
        add_chaser(scene, cube, state, player, "chaser", kChaserStart, 1.0f);

    add_shadow(scene, cube, player);
    add_shadow(scene, cube, chaser);
    spawn_coins(scene, cube, state, player);
    spawn_boost(scene, cube, state, player);
    spawn_heart(scene, cube, state, player);
    spawn_freeze(scene, cube, state, player);
    spawn_shield(scene, cube, state, player);
    spawn_magnet(scene, cube, state, player);

    // A purple gem worth 500 points shows up now and then, but not for long.
    scene.create("gems").on_update = [&scene, &state, &player, cube,
                                      wait = 12.0f](rej::GameObject&, float dt) mutable {
        wait -= dt;
        if (wait > 0.0f || scene.find("gem")) return;
        wait = 20.0f;
        rej::GameObject& gem = scene.create("gem");
        gem.mesh = cube;
        gem.position = {0, -1.5f, 2.6f};
        gem.scale = {0.3f, 0.3f, 0.3f};
        gem.material = {{0.65f, 0.15f, 0.95f}};
        gem.on_update = [&state, &player, left = 8.0f](rej::GameObject& self, float step) mutable {
            left -= step;
            if (length(player.position - self.position) < 0.7f) {
                state.points += 500;
                self.destroy();
            } else if (left <= 0.0f) {
                self.destroy();
            }
        };
    };

    // Collisions and rules.
    scene.create("rules").on_update = [&scene, &state, &player, &chaser,
                                       cube](rej::GameObject&, float) {
        // The player's colour shows which power-up is active.
        player.material.color = state.shield          ? rej::Vector3{0.20f, 0.35f, 0.90f}
                                : state.boost > 0.0f  ? rej::Vector3{0.10f, 0.95f, 0.95f}
                                : state.magnet > 0.0f ? rej::Vector3{0.75f, 0.75f, 0.80f}
                                                      : rej::Vector3{0.95f, 0.95f, 0.95f};
        rej::push_out(player.position, 0.48f, {0, 0, 0}, 1.25f);
        for (const float x : {-2.1f, 2.1f}) { // pillars appear from level 2
            if (state.level < 2) break;
            const rej::Vector3 pillar{x, 0, 0};
            if (player.position.y <= -0.5f) rej::push_out(player.position, 0.48f, pillar, 0.42f);
            for (const char* name : {"chaser", "chaser2"})
                if (rej::GameObject* other = scene.find(name))
                    rej::push_out(other->position, 0.48f, pillar, 0.42f);
        }
        if (player.position.y <= -0.5f) // higher than this clears the small cubes
            for (int i = 0; i < 4; ++i)
                rej::push_out(player.position, 0.48f,
                              scene.find("moon" + std::to_string(i))->position, 0.6f);

        if (state.status != Status::Playing || state.score < kCoinCount) return;
        state.points += 500; // level cleared
        if (state.level == kLevelCount) {
            state.status = Status::Won;
            return;
        }
        ++state.level;
        if (state.level == 2)
            for (const float x : {-2.1f, 2.1f}) {
                rej::GameObject& pillar = scene.create("pillar");
                pillar.mesh = cube;
                pillar.position = {x, -1.4f, 0};
                pillar.scale = {0.3f, 0.5f, 0.3f};
                pillar.material = {{0.55f, 0.57f, 0.62f}};
            }
        state.score = 0;
        state.chaser_wait = 3.0f;
        player.position = kPlayerStart;
        chaser.position = kChaserStart;
        spawn_coins(scene, cube, state, player);
        spawn_boost(scene, cube, state, player);
        spawn_heart(scene, cube, state, player);
        spawn_magnet(scene, cube, state, player);
        spawn_shield(scene, cube, state, player);
        spawn_freeze(scene, cube, state, player);
        if (state.level == 3) // a slower second chaser joins
            add_shadow(scene, cube,
                       add_chaser(scene, cube, state, player, "chaser2", {-4.2f, -1.5f, 0}, 0.6f));
    };
}
