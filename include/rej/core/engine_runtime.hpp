
#pragma once

#include <cstdint>

namespace rej {

class EngineRuntime
{
public:
    EngineRuntime();

    void start();
    void stop();

    bool is_active() const;

    std::uint64_t uptime_milliseconds() const;

private:
    bool active_;

    std::uint64_t start_time_;
};

}
