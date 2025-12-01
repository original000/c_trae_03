#include <iostream>
#include <cstdlib>

int main()
{
    std::cout << "Testing basic memory allocation..." << std::endl;
    
    // 测试基本的malloc和free
    void* ptr1 = malloc(4);
    std::cout << "malloc(4) = 0x" << std::hex << reinterpret_cast<uintptr_t>(ptr1) << std::dec << std::endl;
    free(ptr1);
    std::cout << "free(ptr1) done" << std::endl;
    
    // 测试new和delete
    int* ptr2 = new int(42);
    std::cout << "new int(42) = 0x" << std::hex << reinterpret_cast<uintptr_t>(ptr2) << std::dec << std::endl;
    std::cout << "*ptr2 = " << *ptr2 << std::endl;
    delete ptr2;
    std::cout << "delete ptr2 done" << std::endl;
    
    std::cout << "Test completed successfully." << std::endl;
    
    return 0;
}
