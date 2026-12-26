
#pragma once

#include <cstdint>

namespace rej {

class Application
{
public:
    Application();

    bool initialize();

    void run(std::uint32_t frame_limit = 0);

    void shutdown();

    bool is_running() const;

private:
    bool initialized_;
    bool running_;
};

}
