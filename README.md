# REJ ENGINE

An experimental C++20 game engine with a WebGPU renderer that runs in the browser.

**Live demo:** https://rej-engine.vercel.app/demo/ (needs a browser with WebGPU)

**Editor:** https://rej-engine.vercel.app/editor/ (add, select and edit 3D objects, then press Play)

## What works

- Core: logging, timing, events, input state, files, resources, jobs and threads
- Math: vectors, matrices and quaternions
- Memory: allocators
- Networking: HTTP and JSON
- Graphics: WebGPU renderer, meshes, materials and an orbit camera
- World: scenes and game objects

Basic collision and gravity are in the demo. Planned: full physics, audio, asset loading, AI and ECS.

## Demo game

Collect five gold cubes on each of five levels without being caught.

- Move: on-screen arrows, WASD or arrow keys
- Jump: JUMP or Space (press again in the air for a double jump)
- Pause: Pause button or P
- Restart: Restart button or R
- Points: 100 per gold, 500 per level and 500 per purple gem
- Light blue cube: speed boost
- Pink cube: extra life
- Pale blue cube: freezes the chasers
- Dark blue cube: shield against one catch
- Silver cube: magnet that pulls gold closer
- Difficulty, camera, zoom and full screen buttons are under the arrows
- Game controllers: left stick to move, bottom button to jump

## Build and test

You need CMake 3.20+, a C++20 compiler, pkg-config and libcurl.

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/rej_engine
./build/systems_demo   # needs internet access
```

The web demo is built by GitHub Actions (`.github/workflows/web.yml`).

## Using scenes

```cpp
rej::Scene scene;
rej::GameObject& box = scene.create("box");
box.position = {0, 1, 0};
box.on_update = [](rej::GameObject& self, float dt) { self.position.x += dt; };
scene.update(0.016f);
```

## License

MIT. See [LICENSE](LICENSE).
