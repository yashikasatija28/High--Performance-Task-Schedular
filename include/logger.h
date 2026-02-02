#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <iostream>
#include "platform_concurrency.h"

class Logger {
public:
    enum class Level {
        INFO,
        WARN,
        ERROR,
        DEBUG
    };

    static void logMsg(Level level, const std::string& message);
    
    // Method to emit structured JSON for the frontend
    static void logEvent(const std::string& type, const std::string& json_body);

private:
    static platform::mutex logging_mutex_;
};

#endif // LOGGER_H
