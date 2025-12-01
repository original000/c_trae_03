#include "MemLeakDetectorFinal2.h"
#include <iostream>

// 故意制造内存泄漏的函数
void createLeak()
{
    int* p1 = trackedNew<int>(__FILE__, __LINE__, 42); // 泄漏一个int
    char* p2 = trackedNewArray<char>(__FILE__, __LINE__, 100); // 泄漏一个char数组
}

int main()
{
    std::cout << "Testing final memory leak detector (version 2)..." << std::endl;
    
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
        int* ptr = trackedNew<int>(__FILE__, __LINE__, 100);
        std::cout << "Allocated int at 0x" << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec << std::endl;
        trackedDelete<int>(ptr);
        std::cout << "Deleted int at 0x" << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec << std::endl;
        trackedDelete<int>(ptr); // double-free
        std::cout << "Double-deleted int at 0x" << std::hex << reinterpret_cast<uintptr_t>(ptr) << std::dec << std::endl;
    }
    std::cout << "Double-free errors created." << std::endl;
    
    std::cout << "Program finished. Checking for leaks..." << std::endl;
    
    return 0;
}
