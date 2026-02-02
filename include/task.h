#ifndef TASK_H
#define TASK_H

#include <functional>
#include <chrono>
#include <cstdint>
#include <utility>

struct Task {
    using Clock = std::chrono::steady_clock;

    uint64_t id;
    int priority; // Higher value = Higher priority
    Clock::time_point scheduled_time;
    int retry_count = 0;
    int max_retries = 3;
    std::function<void()> action;

    Task(uint64_t id, int p, Clock::time_point t, std::function<void()> a, int retries = 3)
        : id(id), priority(p), scheduled_time(t), max_retries(retries), action(std::move(a)) {}

    // Default constructor
    Task() : id(0), priority(0), scheduled_time(Clock::now()), action(nullptr) {}
};

// Comparator for priority_queue
struct TaskComparator {
    bool operator()(const Task& a, const Task& b) {
        if (a.scheduled_time != b.scheduled_time) {
            // We want Earliest time at top.
            // priority_queue pops Largest.
            // So we want Earliest > Latest.
            // L > R -> L is "worse" (Wait, strictly: comp(a,b) is true if a comes BEFORE b in ordering? No, max heap: comp(a,b) true if a < b)
            // We want Earliest to be "Max".
            // So Time 10 > Time 20.
            return a.scheduled_time > b.scheduled_time;
        }
        // If times equal, Higher Priority > Lower Priority.
        return a.priority < b.priority;
    }
};

#endif // TASK_H
