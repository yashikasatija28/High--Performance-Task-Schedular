#ifndef PLATFORM_CONCURRENCY_H
#define PLATFORM_CONCURRENCY_H

// Prevent Windows macros from conflicting with STL
#ifndef NOMINMAX
#define NOMINMAX
#endif

// Identify MinGW without threading
#if defined(__MINGW32__) && !defined(_GLIBCXX_HAS_GTHREADS)
    #define USE_WINAPI_THREADS
#endif

#ifdef USE_WINAPI_THREADS
    #include <windows.h>
    #undef ERROR 
    
    #include <process.h>
    #include <functional>
    #include <memory>
    #include <stdexcept>
    #include <chrono>
    
    namespace platform {

        enum class cv_status {
            no_timeout,
            timeout
        };

        // --- Mutex ---
        class mutex {
        public:
            mutex() { InitializeCriticalSection(&cs_); }
            ~mutex() { DeleteCriticalSection(&cs_); }
            void lock() { EnterCriticalSection(&cs_); }
            void unlock() { LeaveCriticalSection(&cs_); }
            // Helper for internal use (removed native_handle usage in CV to avoid complexity)
        private:
            CRITICAL_SECTION cs_;
            mutex(const mutex&) = delete;
            mutex& operator=(const mutex&) = delete;
        };

        // --- Lock Guard ---
        template <typename MutexType>
        class lock_guard {
        public:
            explicit lock_guard(MutexType& m) : m_(m) { m_.lock(); }
            ~lock_guard() { m_.unlock(); }
        private:
            MutexType& m_;
        };

        // --- Unique Lock ---
        template <typename MutexType>
        class unique_lock {
        public:
            explicit unique_lock(MutexType& m) : m_(m), owns_(true) { m_.lock(); }
            ~unique_lock() { if (owns_) m_.unlock(); }
            void lock() { 
                if (!owns_) { m_.lock(); owns_ = true; }
            }
            void unlock() {
                if (owns_) { m_.unlock(); owns_ = false; }
            }
            MutexType* mutex() { return &m_; }
            bool owns_lock() const { return owns_; }
        private:
            MutexType& m_;
            bool owns_;
        };

        // --- Condition Variable (Polling Fallback) ---
        // Uses simple sleep-loop to avoid Vista+ API requirement issues in MinGW
        class condition_variable {
        public:
            condition_variable() = default; 
            ~condition_variable() = default;

            void notify_one() { /* No-op in polling mode, threads wake up periodically */ }
            void notify_all() { /* No-op */ }

            void wait(unique_lock<mutex>& lock) {
                // Release lock, sleep briefly, re-acquire
                lock.unlock();
                Sleep(1); // 1ms polling
                lock.lock();
            }

            template <typename Predicate>
            void wait(unique_lock<mutex>& lock, Predicate pred) {
                while (!pred()) {
                    wait(lock);
                }
            }

            template <typename Clock, typename Duration>
            cv_status wait_until(unique_lock<mutex>& lock, const std::chrono::time_point<Clock, Duration>& abs_time) {
                while (Clock::now() < abs_time) {
                     // Check again? (Predicate usually checked by caller)
                     // If we are just waiting for time:
                     wait(lock);
                     return cv_status::no_timeout; // Rough approximation
                }
                return cv_status::timeout;
            }
        };

        namespace this_thread {
            inline void sleep_for(const std::chrono::milliseconds& ms) {
                Sleep((DWORD)ms.count());
            }
            template <typename Rep, typename Period>
            inline void sleep_for(const std::chrono::duration<Rep, Period>& d) {
                sleep_for(std::chrono::duration_cast<std::chrono::milliseconds>(d));
            }
        }

        // --- Thread ---
        class thread {
            static unsigned int __stdcall StaticThreadProc(void* param) {
                std::unique_ptr<std::function<void()>> func_ptr(static_cast<std::function<void()>*>(param));
                (*func_ptr)();
                return 0;
            }

        public:
            thread() : handle_(NULL), id_(0) {}
            
            template<typename Function, typename... Args>
            explicit thread(Function&& f, Args&&... args) {
                auto func = new std::function<void()>(std::bind(std::forward<Function>(f), std::forward<Args>(args)...));
                
                handle_ = (HANDLE)_beginthreadex(NULL, 0, &StaticThreadProc, func, 0, &id_);
                
                if (!handle_) {
                    delete func;
                    throw std::runtime_error("Failed to create thread");
                }
            }

            thread(thread&& other) noexcept : handle_(other.handle_), id_(other.id_) {
                other.handle_ = NULL;
                other.id_ = 0;
            }
            
            ~thread() {
                if (joinable()) std::terminate();
            }

            bool joinable() const { return handle_ != NULL; }

            void join() {
                if (joinable()) {
                    WaitForSingleObject(handle_, INFINITE);
                    CloseHandle(handle_);
                    handle_ = NULL;
                    id_ = 0;
                }
            }

            static unsigned int hardware_concurrency() { return 4; }

        private:
            HANDLE handle_;
            unsigned int id_;
        };

    } // namespace platform

#else
    // Standard C++
    #include <thread>
    #include <mutex>
    #include <condition_variable>
    
    namespace platform {
        using mutex = std::mutex;
        using lock_guard = std::lock_guard<std::mutex>;
        using unique_lock = std::unique_lock<std::mutex>;
        using condition_variable = std::condition_variable;
        using cv_status = std::cv_status; 
        using thread = std::thread;
        namespace this_thread = std::this_thread;
    }
#endif

#endif // PLATFORM_CONCURRENCY_H
