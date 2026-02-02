#include "platform_concurrency.h"

int main() {
    platform::mutex m;
    platform::lock_guard<platform::mutex> guard(m);
    return 0;
}
