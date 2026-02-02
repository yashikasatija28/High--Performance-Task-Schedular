#include "platform_concurrency.h"
#include <iostream>

void foo(int x) {
    std::cout << "Thread arg: " << x << std::endl;
}

int main() {
    int x = 42;
    platform::thread t(foo, x);
    t.join();
    return 0;
}
