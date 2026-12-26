#pragma once

#include <cstdint>

#include "rej/core/frame_stats.hpp"
#include "rej/core/engine_runtime.hpp"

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
};

}
