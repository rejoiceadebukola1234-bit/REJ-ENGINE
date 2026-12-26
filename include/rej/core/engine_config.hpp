#pragma once

#include <cstdint>
#include <string>

namespace rej {

struct EngineConfig
{
    std::string engine_name = "REJ ENGINE";
    std::string version = "0.1.0";

    std::uint32_t target_fps = 60;

    std::uint32_t window_width = 1280;
    std::uint32_t window_height = 720;

    bool vsync_enabled = true;
    bool debug_mode = true;
};

}