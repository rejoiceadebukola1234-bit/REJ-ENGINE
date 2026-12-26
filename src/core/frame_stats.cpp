
#include "rej/core/frame_stats.hpp"

namespace rej {

void FrameStats::update(double delta_time)
{
    delta_time_ = delta_time;

    ++total_frames_;

    if (delta_time_ > 0.0)
    {
        fps_ = 1.0 / delta_time_;
    }
    else
    {
        fps_ = 0.0;
    }
}

double FrameStats::delta_time() const
{
    return delta_time_;
}

double FrameStats::fps() const
{
    return fps_;
}

std::uint64_t FrameStats::total_frames() const
{
    return total_frames_;
}

}
