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

    runtime_.start();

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

    using Clock = std::chrono::steady_clock;

    auto previous_frame = Clock::now();

    std::uint32_t frame_count = 0;

    while (running_ &&
           (frame_limit == 0 || frame_count < frame_limit))
    {
        auto current_frame = Clock::now();

        std::chrono::duration<double> elapsed =
            current_frame - previous_frame;

        previous_frame = current_frame;

        frame_stats_.update(elapsed.count());

        ++frame_count;

        std::this_thread::sleep_for(
            std::chrono::milliseconds(1)
        );
    }

    running_ = false;

    Logger::info(
        "Total frames: " +
        std::to_string(frame_stats_.total_frames())
    );

    Logger::info(
        "Current FPS: " +
        std::to_string(frame_stats_.fps())
    );

    Logger::info(
        "Average FPS: " +
        std::to_string(frame_stats_.average_fps())
    );

    Logger::info(
        "Minimum FPS: " +
        std::to_string(frame_stats_.minimum_fps())
    );

    Logger::info(
        "Maximum FPS: " +
        std::to_string(frame_stats_.maximum_fps())
    );

    Logger::info(
        "Average frame time: " +
        std::to_string(frame_stats_.average_frame_time() * 1000.0) +
        " ms"
    );

    Logger::info(
        "Runtime uptime: " +
        std::to_string(runtime_.uptime_milliseconds()) +
        " ms"
    );

    Logger::info("Main engine loop stopped.");
}

void Application::shutdown()
{
    if (!initialized_)
    {
        return;
    }

    running_ = false;

    Logger::info("Shutting down REJ ENGINE...");

    runtime_.stop();

    initialized_ = false;

    Logger::info("REJ ENGINE shutdown complete.");
}

bool Application::is_running() const
{
    return running_;
}

}