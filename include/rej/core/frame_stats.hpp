


#pragma once

#include <cstdint>

namespace rej {

class FrameStats
{
public:
    void update(double delta_time);
    void reset();

    double delta_time() const;
    double fps() const;
    double average_fps() const;
    double minimum_fps() const;
    double maximum_fps() const;
    double average_frame_time() const;

    std::uint64_t total_frames() const;

private:
    double delta_time_ = 0.0;
    double fps_ = 0.0;

    double total_frame_time_ = 0.0;
    double minimum_fps_ = 0.0;
    double maximum_fps_ = 0.0;

    std::uint64_t total_frames_ = 0;
};

}


}
