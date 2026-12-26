#pragma once

#include <chrono>

namespace rej {

class Timer
{
public:
    using Clock = std::chrono::steady_clock;

    Timer();

    void reset();

    double elapsed_seconds() const;
    double elapsed_milliseconds() const;

private:
    Clock::time_point start_time_;
};

}