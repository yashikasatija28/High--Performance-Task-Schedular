#include "scheduler.h"
#include "logger.h"
#include "platform_concurrency.h"
#include <iostream>
#include <vector>
#include <string>
#include <sstream>

// Helper to parse commands like "ADD_TASK 50"
void processCommand(const std::string& line, Scheduler& scheduler, int& idCounter) {
    std::stringstream ss(line);
    std::string cmd;
    ss >> cmd;
    
    // Simple command parsing
    if (cmd == "ADD_TASK") {
        int priority = 10;
        ss >> priority;
        idCounter++;
        scheduler.submit(Task(idCounter, priority, std::chrono::steady_clock::now(), []{ 
            platform::this_thread::sleep_for(std::chrono::milliseconds(500)); 
        }));
        Logger::logMsg(Logger::Level::INFO, "Manual Task Added");
    } 
    else if (cmd == "ADD_FAIL") {
        idCounter++;
        scheduler.submit(Task(idCounter, 20, std::chrono::steady_clock::now(), []{ 
            throw std::runtime_error("Manual Failure"); 
        }, 2));
    }
     else if (cmd == "ADD_DELAY") {
        idCounter++;
        scheduler.submit(Task(idCounter, 30, std::chrono::steady_clock::now() + std::chrono::seconds(2), []{ 
            Logger::logMsg(Logger::Level::INFO, "Delayed Task Executed");
        }));
    }
}

int main() {
    Logger::logMsg(Logger::Level::INFO, "=== High-Performance Task Scheduler (Interactive Mode) ===");

    Scheduler scheduler(4); 
    scheduler.start();

    // Initial tasks
    int idCounter = 0;
    
    Logger::logMsg(Logger::Level::INFO, "System Ready. Listening for commands on stdin...");

    // Input loop
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "EXIT") break;
        processCommand(line, scheduler, idCounter);
    }

    Logger::logMsg(Logger::Level::INFO, "Shutting down system...");
    scheduler.stop();

    return 0;
}
