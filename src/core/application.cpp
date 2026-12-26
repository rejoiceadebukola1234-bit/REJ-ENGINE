
#include "rej/core/application.hpp"
#include "rej/core/logger.hpp"

#include <chrono>
#include <thread>
#include <string>

namespace rej {

Application::Application()
    : initialized_(false),
      running_(false)
{
}

bool Application::initialize()
{
    if (initialized_)
    {
        Logger::warning("Application is already initialized.");
        return true;
    }

    Logger::info("Initializing REJ ENGINE...");

    initialized_ = true;

    Logger::info("Application initialized successfully.");

    return true;
}

void Application::run(std::uint32_t frame_limit)
{
    if (!initialized_)
    {
        Logger::error("Cannot run: application is not initialized.");
        return;
    }

    running_ = true;

    Logger::info("Main engine loop started.");

    std::uint32_t frame_count = 0;

    while (running_ &&
           (frame_limit == 0 || frame_count < frame_limit))
    {
        ++frame_count;

        std::this_thread::sleep_for(
            std::chrono::milliseconds(1)
        );
    }

    running_ = false;

    Logger::info(
        "Main engine loop stopped after " +
        std::to_string(frame_count) +
        " frames."
    );
}

void Application::shutdown()
{
    if (!initialized_)
    {
        return;
    }

    running_ = false;

    Logger::info("Shutting down REJ ENGINE...");

    initialized_ = false;

    Logger::info("REJ ENGINE shutdown complete.");
}

bool Application::is_running() const
{
    return running_;
}

}
