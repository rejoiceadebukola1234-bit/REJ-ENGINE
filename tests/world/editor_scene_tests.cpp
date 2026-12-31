#include "../../web/editor/editor_scene.hpp"
#include "check.hpp"

int main() {
    // Picking: the nearest object under the middle of the screen wins.
    rej::OrbitCamera camera;
    std::vector<Item> items(2);
    items[1].position = normalize(camera.position()) * 2.0f; // between camera and origin
    items[1].shape = Shape::Sphere;
    CHECK(pick(items, camera, 0.6f, 0.0f, 0.0f) == 1);
    CHECK(pick(items, camera, 0.6f, 0.99f, 0.99f) == -1);
    items.pop_back();
    CHECK(pick(items, camera, 1.6f, 0.0f, 0.0f) == 0);

    // Dragging: the ground point under the screen centre is where the camera looks.
    rej::Vector3 point{9, 9, 9};
    CHECK(on_ground(camera, 0.6f, 0.0f, 0.0f, 0.0f, point));
    CHECK(length(point) < 1e-3f);
    CHECK(!on_ground(camera, 0.6f, 0.0f, 0.0f, 50.0f, point)); // plane is behind the view

    // Rotation and scale are respected.
    Item bar;
    bar.scale = {3.0f, 0.2f, 0.2f};
    CHECK(hit(bar, {2, 0, 5}, {0, 0, -1}) > 0.0f);
    bar.angles = {0, 90, 0};
    CHECK(hit(bar, {2, 0, 5}, {0, 0, -1}) < 0.0f);

    // Sphere triangles face outwards.
    const rej::MeshData mesh = make_sphere();
    for (std::size_t i = 0; i + 2 < mesh.size(); i += 3) {
        const rej::Vector3 a = mesh[i].position, b = mesh[i + 1].position, c = mesh[i + 2].position;
        CHECK(dot(cross(b - a, c - a), a + b + c) >= -1e-5f);
    }

    // Play: the player moves and a chaser listed before it follows.
    std::vector<Item> level(2);
    level[0].role = Role::Chaser;
    level[0].position = {-3, 0, 0};
    level[1].role = Role::Player;
    rej::Scene scene;
    PlayInput input;
    input.move = {1, 0, 0};
    build_play_scene(scene, level, 0, 1, input);
    scene.update(0.1f);
    CHECK(scene.find("item1")->position.x > 0.3f);
    CHECK(scene.find("item0")->position.x > -3.0f);
    CHECK(level[1].position.x == 0.0f); // editing data is untouched, so Stop restores it

    // Physics: rest on a floor, stop at a wall, jump, and land on top of a box.
    std::vector<Item> room(3);
    room[0].position = {0, -1, 0};
    room[0].scale = {5, 0.1f, 5};
    room[1].role = Role::Player;
    room[1].scale = {0.4f, 0.4f, 0.4f};
    room[1].position = {0, -0.5f, 0};
    room[2].position = {2, -0.4f, 0}; // a box to the right, top at 0.1
    room[2].scale = {0.5f, 0.5f, 0.5f};
    rej::Scene world;
    PlayInput keys;
    build_play_scene(world, room, 0, 1, keys);
    const rej::Vector3& at = world.find("item1")->position;
    const auto run = [&](int frames) {
        for (int i = 0; i < frames; ++i) world.update(1.0f / 30.0f);
    };
    run(30);
    CHECK(near(at.y, -0.5f));
    keys.move = {1, 0, 0};
    run(60);
    CHECK(near(at.x, 1.1f)); // the wall face minus half the player
    keys.jump = true;
    run(12);
    keys.move = {};
    run(30);
    CHECK(near(at.y, 0.5f)); // standing on the box
    keys.move = {-1, 0, 0};
    run(20);
    keys.move = {0, 0, 1};
    run(75); // walk off the edge of the floor
    keys.move = {};
    run(90);
    CHECK(near(at.x, 0.0f) && near(at.y, -0.5f)); // back at the start

    // A slow frame must not drop the player through the floor.
    room[1].position = {0, 3, 0};
    rej::Scene slow;
    build_play_scene(slow, room, 0, 1, keys);
    for (int i = 0; i < 20; ++i) slow.update(0.1f);
    CHECK(near(slow.find("item1")->position.y, -0.5f));

    return failures == 0 ? 0 : 1;
}
