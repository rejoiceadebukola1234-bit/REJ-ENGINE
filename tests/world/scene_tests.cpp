#include "../../web/cube/demo_scene.hpp"
#include "check.hpp"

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
    build_demo_scene(demo, 0);
    FakeRenderer renderer;
    demo.render(renderer);
    require(renderer.draws == 6, "six cubes drawn");
    const float x = demo.find("moon0")->position.x;
    demo.update(1.0f);
    require(demo.find("moon0")->position.x < x, "moon moved");
    return 0;
}
