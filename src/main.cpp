
#include "rej/core/application.hpp"
#include "rej/core/logger.hpp"

int main()
{
    rej::Logger::info("REJ ENGINE v0.1.0");

    rej::Application application;

    if (!application.initialize())
    {
        rej::Logger::error("Engine initialization failed.");
        return 1;
    }

    application.run(100);

    application.shutdown();

    return 0;
}
