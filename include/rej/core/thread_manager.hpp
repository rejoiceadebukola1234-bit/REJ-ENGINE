#pragma once

#include <cstddef>
#include <functional>
#include <future>
#include <vector>

namespace rej {

class ThreadManager {
public:
    ThreadManager() = default;

    ~ThreadManager();

    ThreadManager(const ThreadManager&) = delete;
    ThreadManager& operator=(const ThreadManager&) = delete;

    void submit(std::function<void()> task);

    void wait_all();

    std::size_t active_tasks() const;

private:
    std::vector<std::future<void>> tasks_;
};

}