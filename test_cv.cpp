#include "platform_concurrency.h"
#include <iostream>

int main() {
    platform::mutex m;
    platform::condition_variable cv;
    platform::unique_lock<platform::mutex> lk(m);
    cv.wait_until(lk, std::chrono::steady_clock::now() + std::chrono::milliseconds(10));
    std::cout << "CV success" << std::endl;
    return 0;
}
