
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

    const EngineConfig& config = config_manager_.get_config();

    Logger::info(config.engine_name + " v" + config.version);
    Logger::info("Initializing REJ ENGINE...");

    runtime_.start();

    initialized_ = true;

    Event started_event;
    started_event.type = EventType::ApplicationStarted;
    event_dispatcher_.dispatch(started_event);

    Logger::info("Application initialized successfully.");

    Logger::info(
        "Target FPS: " + std::to_string(config.target_fps)
    );

    Logger::info(
        "Window resolution: " +
        std::to_string(config.window_width) + "x" +
        std::to_string(config.window_height)
    );

    Logger::info(
        std::string("VSync: ") +
        (config.vsync_enabled ? "Enabled" : "Disabled")
    );

    Logger::info(
        std::string("Debug mode: ") +
        (config.debug_mode ? "Enabled" : "Disabled")
    );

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

    const EngineConfig& config = config_manager_.get_config();

    // Each frame has a fixed deadline, so time spent working is not
    // added on top of the wait and rounding does not build up.
    const auto target_frame_time =
        config.target_fps > 0
            ? std::chrono::duration_cast<Clock::duration>(
                  std::chrono::duration<double>(
                      1.0 / static_cast<double>(config.target_fps)))
            : Clock::duration::zero();

    auto next_frame = previous_frame;

    while (running_ &&
           (frame_limit == 0 || frame_count < frame_limit))
    {
        Event frame_started;
        frame_started.type = EventType::FrameStarted;
        event_dispatcher_.dispatch(frame_started);

        ++frame_count;

        Event frame_ended;
        frame_ended.type = EventType::FrameEnded;
        event_dispatcher_.dispatch(frame_ended);

        if (config.target_fps > 0)
        {
            next_frame += target_frame_time;

            // After a long stall, start again instead of rushing to catch up.
            if (next_frame < Clock::now())
                next_frame = Clock::now();

            std::this_thread::sleep_until(next_frame);
        }

        const auto current_frame = Clock::now();

        const std::chrono::duration<double> elapsed =
            current_frame - previous_frame;

        previous_frame = current_frame;

        frame_stats_.update(elapsed.count());
    }

    running_ = false;

    Logger::info(
        "Total frames: " +
        std::to_string(frame_stats_.total_frames())
    );

    Logger::info(
        "Current FPS: " + std::to_string(frame_stats_.fps())
    );

    Logger::info(
        "Average FPS: " + std::to_string(frame_stats_.average_fps())
    );

    Logger::info(
        "Minimum FPS: " + std::to_string(frame_stats_.minimum_fps())
    );

    Logger::info(
        "Maximum FPS: " + std::to_string(frame_stats_.maximum_fps())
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

    Event stopped_event;
    stopped_event.type = EventType::ApplicationStopped;
    event_dispatcher_.dispatch(stopped_event);

    Logger::info("Shutting down REJ ENGINE...");

    runtime_.stop();

    event_dispatcher_.clear();

    initialized_ = false;

    Logger::info("REJ ENGINE shutdown complete.");
}

bool Application::is_running() const
{
    return running_;
}

}
