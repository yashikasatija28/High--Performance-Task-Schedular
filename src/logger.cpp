#include "logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <ctime>

platform::mutex Logger::logging_mutex_;

void Logger::logMsg(Level level, const std::string& message) {
    platform::lock_guard<platform::mutex> lock(logging_mutex_);
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);

    // Standard human-readable log
    std::cout << "[" << std::put_time(std::localtime(&time_t_now), "%Y-%m-%d %H:%M:%S") << "] ";
    
    switch (level) {
        case Level::INFO: std::cout << "[INFO] "; break;
        case Level::WARN: std::cout << "[WARN] "; break;
        case Level::ERROR: std::cout << "[ERROR] "; break;
        case Level::DEBUG: std::cout << "[DEBUG] "; break;
    }
    
    std::cout << message << std::endl;
}

void Logger::logEvent(const std::string& type, const std::string& json_body) {
    platform::lock_guard<platform::mutex> lock(logging_mutex_);
    // Print a special prefix "JSON_EVENT:" that the Node.js bridge can easily regex
    std::cout << "JSON_EVENT:{\"type\": \"" << type << "\", \"data\": " << json_body << "}" << std::endl;
}
