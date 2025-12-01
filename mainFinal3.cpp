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
    std::cout << "Testing final memory leak detector (version 3)..." << std::endl;
    
    // 制造100处泄漏
    std::cout << "Creating 100 memory leaks..." << std::endl;
    for (int i = 0; i < 50; ++i)
    {
        createLeak(); // 每次调用创建2处泄漏，50次共100处
    }
    std::cout << "Leaks created." << std::endl;
    
    std::cout << "Program finished. Checking for leaks..." << std::endl;
    
    return 0;
}
