#include "rej/core/logger.hpp"

#include <iostream>
#include <mutex>

namespace rej {

namespace {
    std::mutex logger_mutex;

    const char* level_name(LogLevel level)
    {
        switch (level)
        {
            case LogLevel::Info:    return "INFO";
            case LogLevel::Warning: return "WARNING";
            case LogLevel::Error:   return "ERROR";
            case LogLevel::Debug:   return "DEBUG";
        }

        return "UNKNOWN";
    }
}

void Logger::log(LogLevel level, std::string_view message)
{
    std::lock_guard<std::mutex> lock(logger_mutex);

    std::ostream& output =
        level == LogLevel::Error ? std::cerr : std::cout;

    output << "[REJ ENGINE] ["
           << level_name(level)
           << "] "
           << message
           << '\n';
}

void Logger::info(std::string_view message)
{
    log(LogLevel::Info, message);
}

void Logger::warning(std::string_view message)
{
    log(LogLevel::Warning, message);
}

void Logger::error(std::string_view message)
{
    log(LogLevel::Error, message);
}

void Logger::debug(std::string_view message)
{
    log(LogLevel::Debug, message);
}

}