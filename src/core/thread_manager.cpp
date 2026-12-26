#include "rej/core/thread_manager.hpp"

#include <algorithm>
#include <chrono>
#include <exception>
#include <future>
#include <utility>

namespace rej {

ThreadManager::~ThreadManager()
{
    try
    {
        wait_all();
    }
    catch (...)
    {
        // Destructors must not throw exceptions.
    }
}

void ThreadManager::submit(std::function<void()> task)
{
    if (!task)
    {
        return;
    }

    tasks_.erase(
        std::remove_if(
            tasks_.begin(),
            tasks_.end(),
            [](std::future<void>& future) {
                return future.wait_for(
                    std::chrono::seconds(0)
                ) == std::future_status::ready;
            }
        ),
        tasks_.end()
    );

    tasks_.push_back(
        std::async(
            std::launch::async,
            std::move(task)
        )
    );
}

void ThreadManager::wait_all()
{
    std::exception_ptr first_error;

    for (auto& task : tasks_)
    {
        try
        {
            task.get();
        }
        catch (...)
        {
            if (!first_error)
            {
                first_error = std::current_exception();
            }
        }
    }

    tasks_.clear();

    if (first_error)
    {
        std::rethrow_exception(first_error);
    }
}

std::size_t ThreadManager::active_tasks() const
{
    std::size_t count = 0;

    for (const auto& task : tasks_)
    {
        if (task.valid() &&
            task.wait_for(std::chrono::seconds(0)) !=
                std::future_status::ready)
        {
            ++count;
        }
    }

    return count;
}

}