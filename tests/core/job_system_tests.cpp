#include "check.hpp"
#include "rej/core/job_system.hpp"

#include <atomic>
#include <stdexcept>

static void run(std::size_t workers) {
    rej::JobSystem jobs(workers);

    // Every index is visited exactly once.
    std::vector<int> visits(1000, 0);
    jobs.parallel_for(visits.size(), 7, [&](std::size_t begin, std::size_t end) {
        for (std::size_t i = begin; i < end; ++i) ++visits[i];
    });
    for (int v : visits) CHECK(v == 1);

    // Jobs can wait on their own sub-jobs without deadlocking.
    std::atomic<int> total{0};
    jobs.parallel_for(8, 1, [&](std::size_t, std::size_t) {
        jobs.parallel_for(8, 1, [&](std::size_t, std::size_t) { ++total; });
    });
    CHECK(total == 64);

    // An exception reaches wait(), after the other jobs have finished.
    rej::JobGroup group;
    std::atomic<int> finished{0};
    jobs.submit(group, [] { throw std::runtime_error("boom"); });
    for (int i = 0; i < 20; ++i) jobs.submit(group, [&] { ++finished; });
    bool threw = false;
    try { jobs.wait(group); } catch (const std::runtime_error&) { threw = true; }
    CHECK(threw);
    CHECK(finished == 20);
    jobs.wait(group); // the group is reusable and the error is cleared
}

int main() {
    for (std::size_t workers : {0, 1, 4}) run(workers);

    // Destroying the system finishes queued jobs.
    for (std::size_t workers : {0, 2}) {
        std::atomic<int> done{0};
        rej::JobGroup group;
        {
            rej::JobSystem jobs(workers);
            for (int i = 0; i < 50; ++i) jobs.submit(group, [&] { ++done; });
        }
        CHECK(done == 50);
    }

    return failures == 0 ? 0 : 1;
}
