#include "worker_pool.h"
#include "logger.h"
#include <sstream>

WorkerPool::~WorkerPool() {
    stop();
}

void WorkerPool::start(size_t num_threads) {
    if (running_) return;
    running_ = true;
    for (size_t i = 0; i < num_threads; ++i) {
        workers_.emplace_back(&WorkerPool::workerLoop, this, i);
    }
    std::stringstream ss;
    ss << "{\"count\": " << num_threads << "}";
    Logger::logEvent("WORKER_POOL_START", ss.str());
    Logger::logMsg(Logger::Level::INFO, "WorkerPool started with " + std::to_string(num_threads) + " threads.");
}

void WorkerPool::stop() {
    if (!running_) return;
    running_ = false;
    
    for (auto& t : workers_) {
        if (t.joinable()) t.join();
    }
    workers_.clear();
    Logger::logEvent("WORKER_POOL_STOP", "{}");
    Logger::logMsg(Logger::Level::INFO, "WorkerPool stopped.");
}

void WorkerPool::workerLoop(int thread_id) {
    Task task;
    while (running_) {
        // Emit idle event
        std::stringstream ss_idle;
        ss_idle << "{\"workerId\": " << thread_id << ", \"status\": \"IDLE\"}";
        Logger::logEvent("WORKER_STATUS", ss_idle.str());

        if (!queue_.pop(task)) {
            break; 
        }

        try {
            // Emit busy event
            std::stringstream ss_busy;
            ss_busy << "{\"workerId\": " << thread_id << ", \"status\": \"BUSY\", \"taskId\": " << task.id << ", \"priority\": " << task.priority << "}";
            Logger::logEvent("WORKER_STATUS", ss_busy.str());
            Logger::logEvent("TASK_START", ss_busy.str()); // Also notify task started

            {
                std::stringstream ss;
                ss << "Worker " << thread_id << " executing Task " << task.id 
                   << " (Priority " << task.priority << ")";
                Logger::logMsg(Logger::Level::DEBUG, ss.str());
            }
            
            if (task.action) {
                task.action();
            }
            
            {
                std::stringstream ss;
                ss << "Worker " << thread_id << " finished Task " << task.id;
                Logger::logMsg(Logger::Level::INFO, ss.str());
            }
            // Emit complete
            std::stringstream ss_comp;
            ss_comp << "{\"taskId\": " << task.id << ", \"workerId\": " << thread_id << "}";
            Logger::logEvent("TASK_COMPLETE", ss_comp.str());

        } catch (const std::exception& e) {
             std::stringstream ss_fail;
             ss_fail << "{\"taskId\": " << task.id << ", \"workerId\": " << thread_id << ", \"reason\": \"" << e.what() << "\"}";
             Logger::logEvent("TASK_FAIL", ss_fail.str());

            std::stringstream ss;
            ss << "Task " << task.id << " failed: " << e.what();
            Logger::logMsg(Logger::Level::ERROR, ss.str());

            if (task.retry_count < task.max_retries) {
                task.retry_count++;
                
                std::stringstream ss_retry;
                ss_retry << "{\"taskId\": " << task.id << ", \"attempt\": " << task.retry_count << "}";
                Logger::logEvent("TASK_RETRY", ss_retry.str());

                Logger::logMsg(Logger::Level::WARN, "Retrying Task " + std::to_string(task.id) + 
                          " (Attempt " + std::to_string(task.retry_count) + ")");
                
                // Backoff
                task.scheduled_time = std::chrono::steady_clock::now() + std::chrono::seconds(1);
                queue_.push(task);
            } else {
                Logger::logMsg(Logger::Level::ERROR, "Task " + std::to_string(task.id) + " failed permanently.");
            }
        } catch (...) {
            Logger::logMsg(Logger::Level::ERROR, "Task " + std::to_string(task.id) + " failed with unknown error.");
        }
    }
}
