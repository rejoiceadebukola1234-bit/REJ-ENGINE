#include "../../web/cube/demo_scene.hpp"
#include "check.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>

static void require(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAILED: %s\n", what);
        std::exit(1);
    }
}

struct FakeRenderer {
    int draws = 0;
    void draw(std::size_t, const rej::Matrix4&, const rej::Material&) { ++draws; }
};

int main() {
    rej::Scene scene;
    rej::GameObject& a = scene.create("a");
    int updates = 0;
    a.on_update = [&](rej::GameObject& self, float) {
        ++updates;
        scene.create("child");
        self.destroy();
    };
    require(scene.find("a") == &a, "find");
    scene.update(0.1f);
    require(updates == 1, "updated once");
    require(scene.find("a") == nullptr, "destroyed");
    require(scene.size() == 1 && scene.find("child"), "created during update");

    rej::Scene demo;
    DemoState state;
    build_demo_scene(demo, 0, state);
    FakeRenderer renderer;
    demo.render(renderer);
    require(renderer.draws == 20, "twenty cubes drawn");
    const float x = demo.find("moon0")->position.x;
    demo.update(1.0f);
    require(demo.find("moon0")->position.x < x, "moon moved");
    rej::GameObject& player = *demo.find("player");
    demo.find("chaser")->destroy(); // tested separately below
    demo.update(0.0f);
    player.position = {0, -1.5f, 0};
    demo.update(0.0f);
    require(std::fabs(rej::length({player.position.x, 0, player.position.z}) - 1.73f) < 0.01f,
            "player pushed out of the centre cube");
    player.position = {0, -1.5f, 4};
    state.move = {1, 0, 0};
    demo.update(0.5f);
    require(player.position.x > 1.9f, "player moved");
    demo.update(10.0f);
    require(player.position.x < 4.7f, "player stays on floor");
    state.move = {};
    player.position = {0, -1.5f, 3};
    state.jump = true;
    demo.update(0.1f);
    require(player.position.y > -1.5f, "jumped");
    for (int i = 0; i < 100; ++i) demo.update(0.02f);
    require(player.position.y == -1.5f, "landed");

    const int before = state.score;
    player.position = {-4, -1.5f, 4};
    demo.update(0.0f);
    require(state.score == before + 1, "coin collected");
    demo.update(0.0f);
    require(state.score == before + 1, "coin counted once");
    rej::Scene chase;
    DemoState idle;
    build_demo_scene(chase, 0, idle);
    rej::GameObject& runner = *chase.find("player");
    rej::GameObject& chaser = *chase.find("chaser");
    chase.update(3.0f);
    chase.update(0.5f);
    require(chaser.position.z > -4.2f, "chaser moves");
    for (int lives = 2; lives >= 0; --lives) {
        idle.chaser_wait = 0;
        runner.position = chaser.position;
        chase.update(0.0f);
        require(idle.lives == lives, "caught costs a life");
    }
    require(idle.status == Status::Lost, "no lives ends the game");

    rej::Scene levels;
    DemoState progress;
    build_demo_scene(levels, 0, progress);
    for (int level = 2; level <= kLevelCount; ++level) {
        progress.score = kCoinCount;
        levels.update(0.0f);
        require(progress.level == level && progress.score == 0, "next level");
    }
    progress.score = kCoinCount;
    levels.update(0.0f);
    require(progress.status == Status::Won, "last level wins");
    rej::Scene air;
    DemoState hop;
    build_demo_scene(air, 0, hop);
    rej::GameObject& jumper = *air.find("player");
    hop.jump = true;
    for (int i = 0; i < 20; ++i) air.update(0.02f);
    const float single = jumper.position.y;
    hop.jump = true;
    for (int i = 0; i < 20; ++i) air.update(0.02f);
    require(jumper.position.y > single, "double jump goes higher");
    jumper.position = {-2.5f, -1.5f, 2.5f};
    for (int i = 0; i < 100; ++i) air.update(0.02f);
    jumper.position = {-2.5f, -1.5f, 2.5f};
    require(hop.boost > 0.0f, "boost collected");
    const int had = hop.lives;
    jumper.position = {2.5f, -0.2f, 2.5f};
    air.update(0.0f);
    require(hop.lives == had + 1, "heart gives a life");
    require(levels.find("chaser2") != nullptr, "second chaser on the last level");
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        s.find("player")->position = {4, -1.5f, 0};
        s.update(0.0f);
        require(d.chaser_wait > 3.0f, "freeze collected");
    }
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        s.find("player")->position = {2.5f, -1.5f, -2.5f};
        s.update(0.0f);
        require(d.shield, "shield collected");
    }
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        s.find("player")->position = {-2.5f, -1.5f, -2.5f};
        s.update(0.0f);
        require(d.magnet > 0.0f, "magnet collected");
    }
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        d.level = 2;
        s.update(0.0f);
        require(s.find("floor")->material.color.y > 0.33f, "level 2 floor");
    }
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        d.shield = true;
        s.update(0.0f);
        require(s.find("player")->material.color.x < 0.5f, "shield colour");
    }
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        require(s.find("pillar") == nullptr, "no pillars on level 1");
        d.score = kCoinCount;
        s.update(0.0f);
        require(s.find("pillar") != nullptr, "pillars on level 2");
        rej::GameObject& p = *s.find("player");
        p.position = {2.1f, -1.5f, 0.1f};
        s.update(0.0f);
        require(p.position.z > 0.8f, "pillar blocks the player");
    }
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        d.level = 5;
        s.update(0.0f);
        require(s.find("floor")->material.color.x < 0.21f, "level 5 floor");
    }
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        s.find("player")->position = {-4, -1.5f, 4};
        s.update(0.0f);
        require(d.points == 100, "gold gives points");
    }
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        d.score = kCoinCount;
        s.update(0.0f);
        require(d.points == 500, "level bonus");
    }
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        s.update(12.0f);
        require(s.find("gem") != nullptr, "gem appears");
        s.update(9.0f);
        require(s.find("gem") == nullptr, "gem leaves");
    }
    {
        rej::Scene s;
        DemoState d;
        build_demo_scene(s, 0, d);
        d.level = 3;
        rej::GameObject& coin = *s.find("coin");
        const float x = coin.position.x;
        s.update(1.0f);
        require(coin.position.x != x, "gold moves on level 3");
    }
    return 0;
}
