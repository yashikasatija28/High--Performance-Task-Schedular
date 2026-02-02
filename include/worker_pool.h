#ifndef WORKER_POOL_H
#define WORKER_POOL_H

#include "task_queue.h"
#include "platform_concurrency.h"
#include <vector>
#include <atomic>

class WorkerPool {
public:
    explicit WorkerPool(TaskQueue& queue) : queue_(queue) {}
    ~WorkerPool();

    void start(size_t num_threads);
    void stop();

private:
    void workerLoop(int thread_id);

    TaskQueue& queue_;
    std::vector<platform::thread> workers_;
    std::atomic<bool> running_{false};
};

#endif // WORKER_POOL_H
