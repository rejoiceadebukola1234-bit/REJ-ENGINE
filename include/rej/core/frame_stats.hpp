
#pragma once

#include <cstdint>

namespace rej {

class FrameStats
{
public:
    void update(double delta_time);

    double delta_time() const;
    double fps() const;

    std::uint64_t total_frames() const;

private:
    double delta_time_ = 0.0;
    double fps_ = 0.0;

    std::uint64_t total_frames_ = 0;
};

}
