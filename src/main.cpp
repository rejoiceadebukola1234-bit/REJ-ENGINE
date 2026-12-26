
#include "rej/core/application.hpp"
#include "rej/core/logger.hpp"
#include "rej/core/thread_manager.hpp"
#include "rej/core/resource_manager.hpp"
#include "rej/network/async_api_client.hpp"

#include <chrono>
#include <thread>
#include <exception>
#include <string>
#include <memory>

int main()
{
    // Test Thread Management System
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

    rej::Logger::info("All background tasks completed!");

    // Test Resource Manager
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

    // Test Asynchronous API Client
    try
    {
        rej::AsyncApiClient api;

        rej::Logger::info("Starting asynchronous API requests...");

        auto get_future = api.get(
            "https://jsonplaceholder.typicode.com/todos/1"
        );

        rej::Logger::info("GET request dispatched.");

        auto post_future = api.post(
            "https://jsonplaceholder.typicode.com/posts",
            rej::JsonValue(rej::JsonValue::Object{
                {
                    "title",
                    rej::JsonValue(std::string("REJ ENGINE Async Test"))
                },
                {
                    "body",
                    rej::JsonValue(std::string("Testing asynchronous networking."))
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
            "Title: " + get_result["title"].as_string()
        );

        const auto post_result = post_future.get();

        rej::Logger::info("Async POST successful!");
        rej::Logger::info(
            "Created post ID: " +
            std::to_string(post_result["id"].as_number())
        );
    }
    catch (const std::exception& error)
    {
        rej::Logger::error(
            std::string("API Error: ") + error.what()
        );
    }

    // Start the Engine
    rej::Application application;

    if (!application.initialize())
    {
        rej::Logger::error("Application initialization failed.");
        return 1;
    }

    application.run(100);
    application.shutdown();

    return 0;
}
