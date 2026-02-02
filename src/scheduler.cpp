#include "scheduler.h"
#include "logger.h"

Scheduler::Scheduler(size_t num_threads) 
    : num_threads_(num_threads), worker_pool_(queue_) {}

Scheduler::~Scheduler() {
    stop();
}

void Scheduler::start() {
    Logger::logMsg(Logger::Level::INFO, "Scheduler starting...");
    worker_pool_.start(num_threads_);
}

void Scheduler::stop() {
    Logger::logMsg(Logger::Level::INFO, "Scheduler stopping...");
    queue_.shutdown(); // Unblock waiting workers
    worker_pool_.stop();
}

void Scheduler::submit(Task task) {
    queue_.push(task);
}
