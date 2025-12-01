#include "LockProfiler.h"
#include <iostream>
#include <vector>
#include <random>

const int NUM_MUTEXES = 10;
const int NUM_THREADS = 4;
const int RUN_TIME_SECONDS = 5;

std::vector<ProfiledMutex> mutexes(NUM_MUTEXES);
std::atomic<bool> running(true);
std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution<> dis(0, NUM_MUTEXES - 1);

void ThreadFunction() {
    while (running) {
        int mutexIndex = dis(gen);
        mutexes[mutexIndex].lock();
        // 模拟一些工作
        std::this_thread::sleep_for(std::chrono::microseconds(10));
        mutexes[mutexIndex].unlock();
        // 模拟线程切换
        std::this_thread::yield();
    }
}

int main() {
    std::cout << "Starting lock profiler..." << std::endl;
    LockProfiler::Instance().Start();

    std::vector<std::thread> threads;
    for (int i = 0; i < NUM_THREADS; ++i) {
        threads.emplace_back(ThreadFunction);
    }

    std::this_thread::sleep_for(std::chrono::seconds(RUN_TIME_SECONDS));
    running = false;

    for (auto& thread : threads) {
        thread.join();
    }

    std::cout << "Stopping lock profiler..." << std::endl;
    LockProfiler::Instance().Stop();

    std::cout << "Generating flamegraph.json..." << std::endl;
    LockProfiler::Instance().OutputFlameGraph("flamegraph.json");

    std::cout << "Done!" << std::endl;
    return 0;
}
