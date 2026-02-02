#include "platform_concurrency.h"
#include <iostream>

class Foo {
public:
    void bar(int x) {
        std::cout << "Member arg: " << x << std::endl;
    }
};

int main() {
    Foo f;
    int x = 42;
    platform::thread t(&Foo::bar, &f, x);
    t.join();
    return 0;
}
