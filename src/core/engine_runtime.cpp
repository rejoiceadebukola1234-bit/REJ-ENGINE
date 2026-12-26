
#include "rej/core/engine_runtime.hpp"

#include <chrono>

namespace rej {

namespace {

std::uint64_t get_current_time_milliseconds()
{
    using namespace std::chrono;

    return static_cast<std::uint64_t>(
        duration_cast<milliseconds>(
            steady_clock::now().time_since_epoch()
        ).count()
    );
}

}

EngineRuntime::EngineRuntime()
    : active_(false),
      start_time_(0)
{
}

void EngineRuntime::start()
{
    if (active_)
    {
        return;
    }

    start_time_ = get_current_time_milliseconds();

    active_ = true;
}

void EngineRuntime::stop()
{
    active_ = false;
}

bool EngineRuntime::is_active() const
{
    return active_;
}

std::uint64_t EngineRuntime::uptime_milliseconds() const
{
    if (!active_)
    {
        return 0;
    }

    return get_current_time_milliseconds() - start_time_;
}

}
