
#pragma once

#include <cstdint>

#include "rej/core/frame_stats.hpp"
#include "rej/core/engine_runtime.hpp"
#include "rej/core/config_manager.hpp"
#include "rej/core/event_dispatcher.hpp"

namespace rej {

class Application
{
public:
    Application();

    bool initialize();

    void run(std::uint32_t frame_limit = 0);

    void shutdown();

    bool is_running() const;

private:
    bool initialized_;
    bool running_;

    FrameStats frame_stats_;
    EngineRuntime runtime_;
    ConfigManager config_manager_;
    EventDispatcher event_dispatcher_;
};

}
