#include "rej/core/timer.hpp"

namespace rej {

Timer::Timer()
    : start_time_(Clock::now())
{
}

void Timer::reset()
{
    start_time_ = Clock::now();
}

double Timer::elapsed_seconds() const
{
    const auto duration = Clock::now() - start_time_;

    return std::chrono::duration<double>(duration).count();
}

double Timer::elapsed_milliseconds() const
{
    const auto duration = Clock::now() - start_time_;

    return std::chrono::duration<double, std::milli>(duration).count();
}

}