
#include "rej/core/frame_stats.hpp"

namespace rej {

void FrameStats::update(double delta_time)
{
    // Ignore invalid or extremely short frame intervals.
    if (delta_time <= 0.0001)
    {
        return;
    }

    delta_time_ = delta_time;

    ++total_frames_;

    total_frame_time_ += delta_time;

    fps_ = 1.0 / delta_time;

    if (total_frames_ == 1)
    {
        minimum_fps_ = fps_;
        maximum_fps_ = fps_;
    }
    else
    {
        if (fps_ < minimum_fps_)
        {
            minimum_fps_ = fps_;
        }

        if (fps_ > maximum_fps_)
        {
            maximum_fps_ = fps_;
        }
    }
}

void FrameStats::reset()
{
    delta_time_ = 0.0;
    fps_ = 0.0;
    total_frame_time_ = 0.0;
    minimum_fps_ = 0.0;
    maximum_fps_ = 0.0;
    total_frames_ = 0;
}

double FrameStats::delta_time() const
{
    return delta_time_;
}

double FrameStats::fps() const
{
    return fps_;
}

double FrameStats::average_fps() const
{
    if (total_frame_time_ <= 0.0)
    {
        return 0.0;
    }

    return static_cast<double>(total_frames_) /
           total_frame_time_;
}

double FrameStats::minimum_fps() const
{
    return minimum_fps_;
}

double FrameStats::maximum_fps() const
{
    return maximum_fps_;
}

double FrameStats::average_frame_time() const
{
    if (total_frames_ == 0)
    {
        return 0.0;
    }

    return total_frame_time_ /
           static_cast<double>(total_frames_);
}

std::uint64_t FrameStats::total_frames() const
{
    return total_frames_;
}

}
