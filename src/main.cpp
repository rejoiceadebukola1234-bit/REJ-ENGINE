#include "rej/core/logger.hpp"

int main()
{
    rej::Logger::info("REJ ENGINE is starting...");
    rej::Logger::debug("Debug logging is active.");
    rej::Logger::warning("This is a warning test.");
    rej::Logger::error("This is an error test.");

    return 0;
}