#include "Coroutine.h"
#include <iostream>
#include <vector>
#include <chrono>
#include <mutex>
#include <condition_variable>

const int kCoroutineCount = 10;
const int kYieldCount = 1000;

std::mutex g_mutex;
std::condition_variable g_cv;
int g_counter = 0;
bool g_ready = false;

void producer(CoroutineScheduler& scheduler, int id) {
    for (int i = 0; i < kYieldCount; ++i) {
        { 
            std::lock_guard<std::mutex> lock(g_mutex);
            g_counter++;
        }
        scheduler.yield();
    }
}

void consumer(CoroutineScheduler& scheduler, int id) {
    for (int i = 0; i < kYieldCount; ++i) {
        { 
            std::lock_guard<std::mutex> lock(g_mutex);
            g_counter--;
        }
        scheduler.yield();
    }
}

int main() {
    CoroutineScheduler scheduler;
    std::vector<CoroutineScheduler::CoroutineID> coroutine_ids;

    // 创建生产者和消费者协程
    for (int i = 0; i < kCoroutineCount / 2; ++i) {
        coroutine_ids.push_back(scheduler.create_coroutine([&scheduler, i]() {
            producer(scheduler, i);
        }));
    }

    for (int i = 0; i < kCoroutineCount / 2; ++i) {
        coroutine_ids.push_back(scheduler.create_coroutine([&scheduler, i]() {
            consumer(scheduler, i);
        }));
    }

    // 启动计时
    auto start_time = std::chrono::high_resolution_clock::now();

    // 初始化条件变量
    { 
        std::lock_guard<std::mutex> lock(g_mutex);
        g_ready = true;
    }
    g_cv.notify_all();

    // 运行调度器
    scheduler.run();

    // 结束计时
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    // 检查结果
    std::cout << "Total yield count: " << kCoroutineCount * kYieldCount << std::endl;
    std::cout << "Final counter value: " << g_counter << std::endl;
    std::cout << "Total time: " << duration << " ms" << std::endl;
    std::cout << "Average time per yield: " << (double)duration / (kCoroutineCount * kYieldCount) << " ms" << std::endl;

    // 检查所有协程是否已完成
    for (auto id : coroutine_ids) {
        if (scheduler.get_status(id) != CoroutineStatus::DEAD) {
            std::cout << "Coroutine " << id << " is not dead" << std::endl;
        }
    }

    return 0;
}
