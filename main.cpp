#include "ObjectPool.h"
#include <iostream>
#include <vector>
#include <chrono>

// 测试用的大对象
struct Big {
    double d[100];
    Big(int x) { /* 构造函数，什么都不做 */ }
};

int main() {
    const size_t object_count = 100;
    
    std::cout << "Testing ObjectPool vs new/delete for " << object_count << " Big objects...\n";
    
    // 测试对象池
    ObjectPool<Big> pool;
    std::vector<Big*> pool_objects;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // 分配对象
    for (size_t i = 0; i < object_count; ++i) {
        Big* obj = pool.allocate();
        new (obj) Big(i); // 定位new
        pool_objects.push_back(obj);
    }
    
    // 释放对象
    for (Big* obj : pool_objects) {
        obj->~Big(); // 显式调用析构函数
        pool.deallocate(obj);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto pool_duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    
    std::cout << "ObjectPool time: " << pool_duration << " ns\n";
    std::cout << "Peak memory used by pool: " << pool.peak_memory() << " bytes\n";
    
    // 测试new/delete
    std::vector<Big*> new_objects;
    
    start = std::chrono::high_resolution_clock::now();
    
    // 分配对象
    for (size_t i = 0; i < object_count; ++i) {
        Big* obj = new Big(i);
        new_objects.push_back(obj);
    }
    
    // 释放对象
    for (Big* obj : new_objects) {
        delete obj;
    }
    
    end = std::chrono::high_resolution_clock::now();
    auto new_duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    
    std::cout << "new/delete time: " << new_duration << " ns\n";
    
    // 比较性能
    if (pool_duration < new_duration) {
        std::cout << "ObjectPool is faster by " << (new_duration - pool_duration) << " ns (" << (static_cast<double>(new_duration) / pool_duration) << "x faster)\n";
    } else {
        std::cout << "new/delete is faster by " << (pool_duration - new_duration) << " ns (" << (static_cast<double>(pool_duration) / new_duration) << "x faster)\n";
    }
    
    return 0;
}
