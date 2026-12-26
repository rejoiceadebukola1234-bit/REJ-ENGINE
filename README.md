REJ-ENGINE/
│
├── .github/
│   ├── workflows/
│   │   └── build.yml
│   ├── ISSUE_TEMPLATE/
│   └── PULL_REQUEST_TEMPLATE.md
│
├── include/
│   └── rej/
│       ├── core/
│       │   ├── engine.hpp
│       │   ├── application.hpp
│       │   ├── logger.hpp
│       │   ├── timer.hpp
│       │   └── config.hpp
│       ├── math/
│       │   ├── vector2.hpp
│       │   ├── vector3.hpp
│       │   ├── vector4.hpp
│       │   └── matrix4.hpp
│       ├── memory/
│       │   ├── allocator.hpp
│       │   └── memory_manager.hpp
│       ├── graphics/
│       │   ├── renderer.hpp
│       │   ├── camera.hpp
│       │   ├── mesh.hpp
│       │   └── material.hpp
│       ├── physics/
│       │   ├── physics_world.hpp
│       │   ├── rigidbody.hpp
│       │   └── collision.hpp
│       ├── audio/
│       │   └── audio_engine.hpp
│       ├── ecs/
│       │   ├── entity.hpp
│       │   ├── component.hpp
│       │   └── system.hpp
│       ├── ai/
│       │   ├── agent.hpp
│       │   └── behavior.hpp
│       └── world/
│           ├── scene.hpp
│           ├── game_object.hpp
│           └── world.hpp
│
├── src/
│   ├── main.cpp
│   ├── core/
│   ├── math/
│   ├── memory/
│   ├── graphics/
│   ├── physics/
│   ├── audio/
│   ├── ecs/
│   ├── ai/
│   └── world/
│
├── tests/
│   ├── CMakeLists.txt
│   ├── core/
│   ├── math/
│   ├── memory/
│   ├── graphics/
│   └── physics/
│
├── examples/
│   ├── hello_engine/
│   ├── math_demo/
│   └── graphics_demo/
│
├── assets/
│   ├── models/
│   ├── textures/
│   ├── audio/
│   └── shaders/
│
├── tools/
│   ├── asset_pipeline/
│   └── build_tools/
│
├── docs/
│   ├── architecture/
│   ├── getting_started/
│   ├── api/
│   └── development/
│
├── scripts/
├── web/
│   ├── public/
│   ├── src/
│   ├── package.json
│   └── index.html
│
├── CMakeLists.txt
├── CMakePresets.json
├── README.md
├── LICENSE
├── CONTRIBUTING.md
├── CHANGELOG.md
├── SECURITY.md
├── .gitignore
└── .editorconfig