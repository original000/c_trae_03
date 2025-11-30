#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cassert>
#include "RingBuffer.h"

using namespace std;
using namespace chrono;

constexpr size_t BUFFER_CAPACITY = 1024; // 2^10
constexpr size_t TOTAL_OPERATIONS = 10000; // 累计1万次操作
constexpr size_t PRODUCER_THREADS = 8;
constexpr size_t CONSUMER_THREADS = 1;

int main() {
    // 打印g++版本
    system("g++ --version");
    cout << endl;

    // 创建MPSC模式的环形缓冲区
    RingBuffer<int> ring_buffer(BUFFER_CAPACITY, true);

    atomic<size_t> produced_count(0);
    atomic<size_t> consumed_count(0);
    atomic<bool> done(false);

    // 生产者线程
    vector<thread> producer_threads;
    for (size_t i = 0; i < PRODUCER_THREADS; ++i) {
        producer_threads.emplace_back([&, thread_id = i]() {
            while (true) {
                size_t current = produced_count.fetch_add(1, memory_order_acq_rel);
                if (current >= TOTAL_OPERATIONS) {
                    break;
                }

                int value = static_cast<int>(current);
                while (!ring_buffer.try_push(value)) {
                    // 缓冲区满，短暂休眠
                    this_thread::yield();
                }
            }
        });
    }

    // 消费者线程
    vector<thread> consumer_threads;
    atomic<long long> sum(0);
    for (size_t i = 0; i < CONSUMER_THREADS; ++i) {
        consumer_threads.emplace_back([&]() {
            int value;
            while (consumed_count.load(memory_order_relaxed) < TOTAL_OPERATIONS) {
                if (ring_buffer.try_pop(value)) {
                    sum += static_cast<long long>(value);
                    consumed_count.fetch_add(1, memory_order_relaxed);
                } else {
                    // 缓冲区空，短暂休眠
                    this_thread::yield();
                }
            }
        });
    }

    // 记录开始时间
    auto start_time = high_resolution_clock::now();

    // 等待所有生产者线程完成
    for (auto& thread : producer_threads) {
        thread.join();
    }

    // 等待所有消费者线程完成
    for (auto& thread : consumer_threads) {
        thread.join();
    }

    // 记录结束时间
    auto end_time = high_resolution_clock::now();
    auto duration = duration_cast<nanoseconds>(end_time - start_time).count();

    // 计算QPS
    double qps = static_cast<double>(TOTAL_OPERATIONS) / (duration / 1e9);

    // 验证正确性：检查sum是否等于0+1+2+...+(TOTAL_OPERATIONS-1)
    long long expected_sum = static_cast<long long>(TOTAL_OPERATIONS - 1) * TOTAL_OPERATIONS / 2;
    bool correct = (sum.load() == expected_sum);

    // 打印结果
    cout << "Ring Buffer Performance Test Results:" << endl;
    cout << "-----------------------------------" << endl;
    cout << "Buffer Capacity: " << BUFFER_CAPACITY << endl;
    cout << "Total Operations: " << TOTAL_OPERATIONS << endl;
    cout << "Producer Threads: " << PRODUCER_THREADS << endl;
    cout << "Consumer Threads: " << CONSUMER_THREADS << endl;
    cout << "Duration: " << duration << " ns" << endl;
    cout << "QPS: " << qps << " ops/sec" << endl;
    cout << "Correctness: " << (correct ? "PASS" : "FAIL") << endl;
    if (!correct) {
        cout << "Expected Sum: " << expected_sum << endl;
        cout << "Actual Sum: " << sum.load() << endl;
    }

    return correct ? EXIT_SUCCESS : EXIT_FAILURE;
}
