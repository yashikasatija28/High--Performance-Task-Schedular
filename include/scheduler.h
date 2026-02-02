#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "task_queue.h"
#include "worker_pool.h"
#include "platform_concurrency.h"
#include <memory>

class Scheduler {
public:
    Scheduler(size_t num_threads = platform::thread::hardware_concurrency());
    ~Scheduler();

    void start();
    void stop();

    void submit(Task task);

private:
    size_t num_threads_;
    TaskQueue queue_;
    WorkerPool worker_pool_;
};

#endif // SCHEDULER_H
