#pragma once

#include <algorithm>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace rej {

class JobSystem;

// Tracks a batch of jobs. Always wait() on a group before destroying it.
class JobGroup {
public:
    JobGroup() = default;
    JobGroup(const JobGroup&) = delete;
    JobGroup& operator=(const JobGroup&) = delete;

private:
    friend class JobSystem;
    std::size_t pending_ = 0;      // guarded by JobSystem::mutex_
    std::exception_ptr error_;     // guarded by JobSystem::mutex_
};

// Fixed pool of worker threads with one shared queue.
// With 0 workers, jobs run inside wait(), so single-threaded web builds work.
class JobSystem {
public:
    explicit JobSystem(std::size_t workers = default_workers()) {
        try {
            for (std::size_t i = 0; i < workers; ++i)
                threads_.emplace_back([this] { work(); });
        } catch (...) {
            shutdown();
            throw;
        }
    }

    // Finishes all queued jobs. Errors nobody waited for are dropped.
    ~JobSystem() { shutdown(); }

    JobSystem(const JobSystem&) = delete;
    JobSystem& operator=(const JobSystem&) = delete;

    // Leaves one core for the main thread.
    static std::size_t default_workers() {
        const unsigned cores = std::thread::hardware_concurrency();
        return cores > 1 ? cores - 1 : 0;
    }

    std::size_t worker_count() const { return threads_.size(); }

    void submit(JobGroup& group, std::function<void()> job) {
        if (!job) return;
        {
            std::lock_guard lock(mutex_);
            queue_.push_back({std::move(job), &group});
            ++group.pending_;
        }
        changed_.notify_all();
    }

    // Runs queued jobs while waiting, so a job may safely wait on its own sub-jobs.
    // Rethrows the first exception thrown by a job in the group.
    void wait(JobGroup& group) {
        std::unique_lock lock(mutex_);
        while (group.pending_ > 0) {
            if (queue_.empty()) {
                changed_.wait(lock, [&] { return group.pending_ == 0 || !queue_.empty(); });
            } else {
                run_one(lock);
            }
        }
        if (auto error = std::exchange(group.error_, nullptr)) {
            lock.unlock();
            std::rethrow_exception(error);
        }
    }

    // Calls fn(begin, end) over [0, count) in chunks of at most grain items.
    template <typename Fn>
    void parallel_for(std::size_t count, std::size_t grain, Fn fn) {
        grain = std::max<std::size_t>(grain, 1);
        JobGroup group;
        try {
            for (std::size_t begin = 0; begin < count;) {
                const std::size_t end = begin + std::min(grain, count - begin);
                submit(group, [&fn, begin, end] { fn(begin, end); });
                begin = end;
            }
        } catch (...) {
            // Queued jobs still refer to fn and group.
            try { wait(group); } catch (...) {}
            throw;
        }
        wait(group);
    }

private:
    struct Job {
        std::function<void()> run;
        JobGroup* group;
    };

    // Called with the lock held and a non-empty queue.
    void run_one(std::unique_lock<std::mutex>& lock) {
        Job job = std::move(queue_.front());
        queue_.pop_front();
        lock.unlock();

        std::exception_ptr error;
        try {
            job.run();
        } catch (...) {
            error = std::current_exception();
        }
        job.run = nullptr; // destroy captures before the group counts as done

        lock.lock();
        if (error && !job.group->error_) job.group->error_ = error;
        if (--job.group->pending_ == 0) changed_.notify_all();
    }

    void work() {
        std::unique_lock lock(mutex_);
        for (;;) {
            changed_.wait(lock, [this] { return stopping_ || !queue_.empty(); });
            if (queue_.empty()) return;
            run_one(lock);
        }
    }

    void shutdown() {
        {
            std::unique_lock lock(mutex_);
            stopping_ = true;
            while (!queue_.empty()) run_one(lock);
        }
        changed_.notify_all();
        for (auto& thread : threads_) thread.join();
        threads_.clear();
    }

    std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<Job> queue_;
    std::vector<std::thread> threads_;
    bool stopping_ = false;
};

} // namespace rej
