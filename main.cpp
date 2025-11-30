#include <iostream>
#include <chrono>
#include <vector>
#include "ThreadPool.h"

// 第一步：系统信息检测
static void print_system_info() {
    std::cout << "=== System Information ===" << std::endl;

    // 检测操作系统
#ifdef _WIN32
    std::cout << "Operating System: Windows" << std::endl;
#elif __linux__
    std::cout << "Operating System: Linux" << std::endl;
#else
    std::cout << "Operating System: Unknown" << std::endl;
#endif

    // 检测g++版本
    std::cout << "g++ Version: " << __GNUC__ << "." << __GNUC_MINOR__ << "." << __GNUC_PATCHLEVEL__ << std::endl;

    // 检测C++14支持
#ifdef __cplusplus
    if (__cplusplus >= 201402L) {
        std::cout << "C++14 Support: Yes (__cplusplus = " << __cplusplus << ")" << std::endl;
    } else {
        std::cout << "C++14 Support: No (__cplusplus = " << __cplusplus << ")" << std::endl;
    }
#endif

    std::cout << "==========================" << std::endl << std::endl;
}

// 斐波那契函数（用于基准测试）
long long fibonacci(int n) {
    if (n <= 1) {
        return n;
    }
    return fibonacci(n - 1) + fibonacci(n - 2);
}

int main() {
    // 打印系统信息
    print_system_info();

    // 第二步：线程池基准测试
    const size_t thread_count = 8;
    const size_t task_count = 100;
    const int fibonacci_number = 40;

    std::cout << "=== Benchmark Start ===" << std::endl;
    std::cout << "Thread Count: " << thread_count << std::endl;
    std::cout << "Task Count: " << task_count << std::endl;
    std::cout << "Fibonacci Number: " << fibonacci_number << std::endl;

    // 创建线程池
    ThreadPool pool(thread_count);

    // 记录开始时间
    auto start = std::chrono::high_resolution_clock::now();

    // 提交100个斐波那契任务
    std::vector<std::future<long long>> futures;
    futures.reserve(task_count);

    for (size_t i = 0; i < task_count; ++i) {
        futures.emplace_back(pool.submit(fibonacci, fibonacci_number));
    }

    // 等待所有任务完成并获取结果
    long long sum = 0;
    for (auto& future : futures) {
        sum += future.get();
    }

    // 记录结束时间
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::cout << "Total Time: " << duration << " ms" << std::endl;
    std::cout << "Total Sum of Results: " << sum << std::endl;
    std::cout << "=== Benchmark End ===" << std::endl;

    return 0;
}
