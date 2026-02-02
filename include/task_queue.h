#ifndef TASK_QUEUE_H
#define TASK_QUEUE_H

#include "task.h"
#include "platform_concurrency.h"
#include "logger.h" // Added for logging
#include <queue>
#include <vector>
#include <chrono>
#include <sstream>

class TaskQueue {
public:
    void push(const Task& task) {
        {
            platform::lock_guard<platform::mutex> lock(mutex_);
            queue_.push(task);
            
            // Emit Queue Event
            std::stringstream ss;
            ss << "{\"taskId\": " << task.id << ", \"priority\": " << task.priority << ", \"size\": " << queue_.size() << "}";
            Logger::logEvent("QUEUE_PUSH", ss.str());
        }
        cv_.notify_all();
    }

    bool pop(Task& out_task) {
        platform::unique_lock<platform::mutex> lock(mutex_);
        
        while (true) {
            if (shutdown_ && queue_.empty()) {
                return false;
            }

            if (queue_.empty()) {
                if (shutdown_) return false;
                cv_.wait(lock);
            } else {
                const Task& top_task = queue_.top();
                auto now = Task::Clock::now();

                if (top_task.scheduled_time <= now) {
                    out_task = top_task;
                    queue_.pop();
                    
                    std::stringstream ss;
                    ss << "{\"taskId\": " << out_task.id << ", \"size\": " << queue_.size() << "}";
                    Logger::logEvent("QUEUE_POP", ss.str());
                    
                    return true;
                } else {
                    auto status = cv_.wait_until(lock, top_task.scheduled_time);
                    if (status == platform::cv_status::timeout) {
                         // Timeout reached
                    }
                }
            }
        }
    }

    void shutdown() {
        {
            platform::lock_guard<platform::mutex> lock(mutex_);
            shutdown_ = true;
        }
        cv_.notify_all();
    }

    bool isEmpty() {
        platform::lock_guard<platform::mutex> lock(mutex_);
        return queue_.empty();
    }

private:
    std::priority_queue<Task, std::vector<Task>, TaskComparator> queue_;
    platform::mutex mutex_;
    platform::condition_variable cv_;
    bool shutdown_ = false;
};

#endif // TASK_QUEUE_H
