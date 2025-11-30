#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include "AsyncLogger.h"

const int kThreadCount = 8;
const int kLogLinesPerThread = 10000;

void logThread(AsyncLogger* logger, int threadId) {
    for (int i = 0; i < kLogLinesPerThread; ++i) {
        LOG_INFO(logger, "Thread " << threadId << ": Log line " << i);
    }
}

int main() {
    // 打印g++版本
    system("g++ --version");

    AsyncLogger logger("test_log");
    logger.start();

    std::cout << "Starting " << kThreadCount << " threads to log..." << std::endl;
    auto start = std::chrono::high_resolution_clock::now();

    std::vector<std::thread> threads;
    for (int i = 0; i < kThreadCount; ++i) {
        threads.emplace_back(logThread, &logger, i);
    }

    for (auto& t : threads) {
        t.join();
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::cout << "All threads finished logging. Total time: " << duration << " ms" << std::endl;
    std::cout << "Total log lines: " << kThreadCount * kLogLinesPerThread << std::endl;
    std::cout << "Log throughput: " << (kThreadCount * kLogLinesPerThread) / (duration / 1000.0) << " lines/sec" << std::endl;

    logger.stop();

    return 0;
}
