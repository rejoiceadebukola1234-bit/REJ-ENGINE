#include "rej/core/logger.hpp"
#include "rej/core/timer.hpp"

#include <thread>
#include <chrono>

int main()
{
    rej::Logger::info("REJ ENGINE is starting...");

    rej::Timer timer;

    std::this_thread::sleep_for(
        std::chrono::milliseconds(100)
    );

    rej::Logger::info(
        "Elapsed time: " +
        std::to_string(timer.elapsed_milliseconds()) +
        " ms"
    );

    timer.reset();

    rej::Logger::info("Timer has been reset.");

    return 0;
}