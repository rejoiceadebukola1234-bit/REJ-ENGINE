#include "rej/core/application.hpp"
#include "rej/core/logger.hpp"
#include "rej/network/api_client.hpp"

#include <exception>
#include <string>

int main()
{
    rej::Logger::info("REJ ENGINE v0.1.0");

    try
    {
        rej::ApiClient api;

        rej::Logger::info("Testing reusable API Client...");

        const auto result = api.get(
            "https://jsonplaceholder.typicode.com/todos/1"
        );

        rej::Logger::info("API GET successful!");

        rej::Logger::info(
            "Title: " + result["title"].as_string()
        );

        rej::JsonValue::Object data;

        data.emplace(
            "title",
            rej::JsonValue(std::string("REJ ENGINE API Test"))
        );

        data.emplace(
            "body",
            rej::JsonValue(std::string("Testing reusable API Client."))
        );

        data.emplace(
            "userId",
            rej::JsonValue(1.0)
        );

        const auto response = api.post(
            "https://jsonplaceholder.typicode.com/posts",
            rej::JsonValue(data)
        );

        rej::Logger::info("API POST successful!");

        rej::Logger::info(
            "Created post ID: " +
            std::to_string(response["id"].as_number())
        );
    }
    catch (const std::exception& error)
    {
        rej::Logger::error(
            "API Client error: " + std::string(error.what())
        );
    }

    rej::Application application;

    if (!application.initialize())
    {
        rej::Logger::error("Engine initialization failed.");
        return 1;
    }

    application.run(100);
    application.shutdown();

    return 0;
}