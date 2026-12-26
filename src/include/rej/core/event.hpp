#pragma once

#include <cstdint>

namespace rej {

enum class EventType : std::uint8_t
{
    None = 0,
    ApplicationStarted,
    ApplicationStopped,
    FrameStarted,
    FrameEnded,
    WindowResized
};

struct Event
{
    EventType type = EventType::None;

    bool handled = false;
};

}