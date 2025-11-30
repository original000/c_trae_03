#include "Coroutine.h"
#include <iostream>
#include <vector>
#include <chrono>

const int kCoroutineCount = 10;
const int kYieldCount = 1000;

void simple_coroutine(CoroutineScheduler& scheduler, int id) {
    for (int i = 0; i < kYieldCount; ++i) {
        if (i % 100 == 0) {
            std::cout << "Coroutine " << id << " is running, iteration " << i << std::endl;
        }
        scheduler.yield();
    }
    std::cout << "Coroutine " << id << " finished" << std::endl;
}

int main() {
    CoroutineScheduler scheduler;
    std::vector<CoroutineScheduler::CoroutineID> coroutine_ids;

    // 创建协程
    for (int i = 0; i < kCoroutineCount; ++i) {
        coroutine_ids.push_back(scheduler.create_coroutine([&scheduler, i]() {
            simple_coroutine(scheduler, i);
        }));
    }

    // 启动计时
    auto start_time = std::chrono::high_resolution_clock::now();

    // 运行调度器
    scheduler.run();

    // 结束计时
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    // 检查结果
    std::cout << "Total yield count: " << kCoroutineCount * kYieldCount << std::endl;
    std::cout << "Total time: " << duration << " ms" << std::endl;
    std::cout << "Average time per yield: " << (double)duration / (kCoroutineCount * kYieldCount) << " ms" << std::endl;

    // 检查所有协程是否已完成
    for (auto id : coroutine_ids) {
        if (scheduler.get_status(id) != CoroutineStatus::DEAD) {
            std::cout << "Coroutine " << id << " is not dead" << std::endl;
        } else {
            std::cout << "Coroutine " << id << " is dead" << std::endl;
        }
    }

    return 0;
}
