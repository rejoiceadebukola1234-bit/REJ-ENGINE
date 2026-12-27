#include "rej/core/application.hpp"
#include "rej/core/logger.hpp"

int main()
{
    rej::Application application;

    if (!application.initialize())
    {
        rej::Logger::error("Application initialization failed.");
        return 1;
    }

    application.run(100);
    application.shutdown();

    return 0;
}
