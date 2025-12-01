#include "MemLeakDetectorSimple.h"
#include <iostream>

// 故意制造内存泄漏的函数
void createLeak()
{
    new int(42); // 泄漏一个int
    new char[100]; // 泄漏一个char数组
}

int main()
{
    std::cout << "Testing simple memory leak detector..." << std::endl;
    
    // 制造100处泄漏
    std::cout << "Creating 100 memory leaks..." << std::endl;
    for (int i = 0; i < 50; ++i)
    {
        createLeak(); // 每次调用创建2处泄漏，50次共100处
    }
    std::cout << "Leaks created." << std::endl;
    
    // 制造10次double-free
    std::cout << "Creating 10 double-free errors..." << std::endl;
    for (int i = 0; i < 10; ++i)
    {
        int* ptr = new int(100);
        std::cout << "Allocated int at 0x" << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec << std::endl;
        delete ptr;
        std::cout << "Deleted int at 0x" << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec << std::endl;
        delete ptr; // double-free
        std::cout << "Double-deleted int at 0x" << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec << std::endl;
    }
    std::cout << "Double-free errors created." << std::endl;
    
    std::cout << "Program finished. Checking for leaks..." << std::endl;
    
    return 0;
}
