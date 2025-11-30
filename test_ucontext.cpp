#include <ucontext.h>
#include <iostream>

int main() {
    ucontext_t uc;
    getcontext(&uc);
    std::cout << "ucontext is supported" << std::endl;
    return 0;
}