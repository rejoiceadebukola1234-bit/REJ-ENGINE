#include "rej/core/application.hpp"
#include "rej/core/logger.hpp"
#include "rej/network/http_client.hpp"

int main()
{
    rej::Logger::info("REJ ENGINE v0.1.0");

    // Test HTTPS networking
    rej::HttpClient http;

    rej::Logger::info("Testing HTTPS connection...");

    const rej::HttpResponse response =
        http.get("https://example.com");

    if (response.success)
    {
        rej::Logger::info("HTTPS connection successful!");

        rej::Logger::info(
            "HTTP Status: " +
            std::to_string(response.status_code)
        );

        rej::Logger::info(
            "Received response from website."
        );
    }
    else
    {
        rej::Logger::error(
            "HTTPS request failed: " +
            response.error_message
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