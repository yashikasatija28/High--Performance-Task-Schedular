@echo off
echo ==========================================
echo Building High-Performance Task Scheduler
echo ==========================================

REM Check if g++ is available
where g++ >nul 2>nul
if %ERRORLEVEL% NEQ 0 goto :no_compiler

echo Compiling with g++...
g++ -std=c++17 -Iinclude main.cpp src/logger.cpp src/worker_pool.cpp src/scheduler.cpp -o task_scheduler.exe

if %ERRORLEVEL% NEQ 0 goto :build_failed

echo.
echo Build Successful! running application...
echo ==========================================
task_scheduler.exe
echo ==========================================
pause
exit /b 0

:no_compiler
echo Error: g++ not found. Please install a C++ compiler.
pause
exit /b 1

:build_failed
echo.
echo ==========================================
echo BUILD FAILED
echo ==========================================
echo Common Cause: Compilation errors. Check output above.
pause
exit /b 1
