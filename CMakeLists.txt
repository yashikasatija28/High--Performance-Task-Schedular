cmake_minimum_required(VERSION 3.10)
project(HighPerformanceTaskScheduler VERSION 1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Include directories
include_directories(include)

# Source files
set(SOURCES
    src/logger.cpp
    src/worker_pool.cpp
    src/scheduler.cpp
    main.cpp
)

# Executable
add_executable(TaskSchedulerDemo ${SOURCES})

# Threading support
find_package(Threads REQUIRED)
target_link_libraries(TaskSchedulerDemo Threads::Threads)
