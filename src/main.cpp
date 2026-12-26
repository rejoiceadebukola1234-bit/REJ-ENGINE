#include "rej/core/application.hpp"
#include "rej/core/logger.hpp"

#include "rej/network/http_client.hpp"
#include "rej/network/http_request.hpp"
#include "rej/network/json_parser.hpp"
#include "rej/network/json_writer.hpp"

#include <exception>
#include <string>

int main()
{
    rej::Logger::info("REJ ENGINE v0.1.0");

    // Create JSON data
    rej::JsonValue::Object data;

    data.emplace(
        "title",
        rej::JsonValue(std::string("REJ ENGINE API Test"))
    );

    data.emplace(
        "body",
        rej::JsonValue(std::string("Testing JSON POST requests."))
    );

    data.emplace(
        "userId",
        rej::JsonValue(1.0)
    );

    rej::JsonValue payload(data);

    // Serialize JSON
    const std::string json_body =
        rej::JsonWriter::stringify(payload);

    rej::Logger::info("JSON serialization successful!");

    // Send HTTP POST request
    rej::HttpClient http;

    rej::HttpRequest request;

    request.method = rej::HttpMethod::Post;
    request.url = "https://jsonplaceholder.typicode.com/posts";

    request.headers["Content-Type"] = "application/json";

    request.body = json_body;

    rej::Logger::info("Sending JSON to API...");

    const auto response = http.send(request);

    if (response.success)
    {
        try
        {
            const auto result =
                rej::JsonParser::parse(response.body);

            rej::Logger::info("HTTP POST successful!");

            rej::Logger::info(
                "Created post ID: " +
                std::to_string(
                    result["id"].as_number()
                )
            );

            rej::Logger::info(
                "Server response: " +
                result["title"].as_string()
            );
        }
        catch (const std::exception& error)
        {
            rej::Logger::error(
                "Response parsing failed: " +
                std::string(error.what())
            );
        }
    }
    else
    {
        rej::Logger::error(
            "HTTP POST failed: " + response.error_message
        );
    }

    // Run engine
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