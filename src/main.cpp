#include "rej/core/application.hpp"
#include "rej/core/logger.hpp"
#include "rej/network/http_client.hpp"
#include "rej/network/json_parser.hpp"

#include <string>

int main()
{
    rej::Logger::info("REJ ENGINE v0.1.0");

    rej::HttpClient http;

    rej::Logger::info("Requesting JSON API...");

    const auto response =
        http.get("https://jsonplaceholder.typicode.com/todos/1");

    if (response.success)
    {
        try
        {
            const auto json =
                rej::JsonParser::parse(response.body);

            rej::Logger::info("JSON parsing successful!");

            rej::Logger::info(
                "Title: " + json["title"].as_string()
            );

            rej::Logger::info(
                "Completed: " +
                std::string(
                    json["completed"].as_boolean()
                        ? "true" : "false"
                )
            );
        }
        catch (const std::exception& error)
        {
            rej::Logger::error(
                "JSON parsing failed: " +
                std::string(error.what())
            );
        }
    }
    else
    {
        rej::Logger::error(
            "HTTP request failed: " + response.error_message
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