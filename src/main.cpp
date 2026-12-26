
#include "rej/core/application.hpp"
#include "rej/core/logger.hpp"
#include "rej/core/thread_manager.hpp"
#include "rej/core/resource_manager.hpp"
#include "rej/core/file_system.hpp"
#include "rej/core/input.hpp"
#include "rej/network/async_api_client.hpp"

#include <chrono>
#include <thread>
#include <exception>
#include <string>
#include <memory>

int main()
{
    // ========================================
    // 1. THREAD MANAGEMENT SYSTEM
    // ========================================

    rej::Logger::info("Testing Thread Manager...");

    rej::ThreadManager thread_manager;

    for (int i = 1; i <= 3; ++i)
    {
        thread_manager.submit([i]() {

            rej::Logger::info(
                "Background task " +
                std::to_string(i) +
                " started."
            );

            std::this_thread::sleep_for(
                std::chrono::milliseconds(200)
            );

            rej::Logger::info(
                "Background task " +
                std::to_string(i) +
                " completed."
            );
        });
    }

    thread_manager.wait_all();

    rej::Logger::info(
        "All background tasks completed!"
    );


    // ========================================
    // 2. RESOURCE MANAGEMENT SYSTEM
    // ========================================

    rej::Logger::info("Testing Resource Manager...");

    rej::ResourceManager resources;

    auto test_resource = std::make_shared<std::string>(
        "REJ ENGINE Resource Test"
    );

    resources.add("test_resource", test_resource);

    auto loaded_resource =
        resources.get<std::string>("test_resource");

    if (loaded_resource)
    {
        rej::Logger::info(
            "Resource loaded: " + *loaded_resource
        );
    }

    rej::Logger::info(
        "Total resources: " +
        std::to_string(resources.size())
    );

    resources.remove("test_resource");

    rej::Logger::info(
        "Resources after removal: " +
        std::to_string(resources.size())
    );


    // ========================================
    // 3. FILE SYSTEM
    // ========================================

    rej::Logger::info("Testing File System...");

    const std::string test_directory = "rej_test_data";

    const std::string test_path =
        test_directory + "/test.txt";

    if (rej::FileSystem::create_directories(test_directory))
    {
        rej::Logger::info("Test directory created.");
    }

    if (rej::FileSystem::write_file(
            test_path,
            "REJ ENGINE File System Test"))
    {
        rej::Logger::info("File written successfully.");
    }

    std::string file_content;

    if (rej::FileSystem::read_file(test_path, file_content))
    {
        rej::Logger::info(
            "File content: " + file_content
        );
    }

    rej::Logger::info(
        "File size: " +
        std::to_string(
            rej::FileSystem::file_size(test_path)
        )
    );

    rej::Logger::info(
        "File exists: " +
        std::string(
            rej::FileSystem::exists(test_path) ? "Yes" : "No"
        )
    );

    if (rej::FileSystem::remove_file(test_path))
    {
        rej::Logger::info("Test file removed.");
    }


    // ========================================
    // 4. INPUT SYSTEM
    // ========================================

    rej::Logger::info("Testing Input System...");

    rej::Input input;

    // Simulate pressing A
    input.set_key_state(rej::KeyCode::A, true);

    if (input.is_key_pressed(rej::KeyCode::A))
    {
        rej::Logger::info("A key is pressed.");
    }

    if (input.is_key_down(rej::KeyCode::A))
    {
        rej::Logger::info("A key down detected.");
    }

    // Advance input state
    input.update();

    // Simulate releasing A
    input.set_key_state(rej::KeyCode::A, false);

    if (input.is_key_released(rej::KeyCode::A))
    {
        rej::Logger::info("A key released.");
    }

    // Test mouse button
    input.set_mouse_button_state(
        rej::MouseButton::Left,
        true
    );

    input.set_mouse_position(150, 250);

    if (input.is_mouse_button_pressed(
            rej::MouseButton::Left))
    {
        rej::Logger::info("Left mouse button pressed.");
    }

    rej::Logger::info(
        "Mouse position: " +
        std::to_string(input.mouse_x()) +
        ", " +
        std::to_string(input.mouse_y())
    );


    // ========================================
    // 5. ASYNCHRONOUS API CLIENT
    // ========================================

    try
    {
        rej::AsyncApiClient api;

        rej::Logger::info(
            "Starting asynchronous API requests..."
        );

        auto get_future = api.get(
            "https://jsonplaceholder.typicode.com/todos/1"
        );

        rej::Logger::info("GET request dispatched.");

        auto post_future = api.post(
            "https://jsonplaceholder.typicode.com/posts",
            rej::JsonValue(rej::JsonValue::Object{
                {
                    "title",
                    rej::JsonValue(
                        std::string("REJ ENGINE Async Test")
                    )
                },
                {
                    "body",
                    rej::JsonValue(
                        std::string("Testing asynchronous networking.")
                    )
                },
                {
                    "userId",
                    rej::JsonValue(1.0)
                }
            })
        );

        rej::Logger::info("POST request dispatched.");

        const auto get_result = get_future.get();

        rej::Logger::info("Async GET successful!");

        rej::Logger::info(
            "Title: " +
            get_result["title"].as_string()
        );

        const auto post_result = post_future.get();

        rej::Logger::info("Async POST successful!");

        rej::Logger::info(
            "Created post ID: " +
            std::to_string(
                post_result["id"].as_number()
            )
        );
    }
    catch (const std::exception& error)
    {
        rej::Logger::error(
            std::string("API Error: ") + error.what()
        );
    }


    // ========================================
    // 6. ENGINE INITIALIZATION AND RUNTIME
    // ========================================

    rej::Application application;

    if (!application.initialize())
    {
        rej::Logger::error(
            "Application initialization failed."
        );

        return 1;
    }

    application.run(100);

    application.shutdown();

    return 0;
}
