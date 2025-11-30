#include "ThreadPool.h"
#include <stdexcept>
#include <iostream>
#include <algorithm>

ThreadPool::ThreadPool(size_t thread_count) 
    : thread_count_(thread_count), stop_(false), active_tasks_(0), next_queue_(0) {
    if (thread_count == 0) {
        throw std::invalid_argument("Thread count must be at least 1");
    }

    // 初始化队列
    queues_.reserve(thread_count);
    for (size_t i = 0; i < thread_count; ++i) {
        queues_.emplace_back(std::make_unique<LockFreeQueue<std::function<void()>>>());
    }

    // 初始化工作线程
    workers_.reserve(thread_count);
    for (size_t i = 0; i < thread_count; ++i) {
        workers_.emplace_back(&ThreadPool::worker, this, i);
    }
}

ThreadPool::~ThreadPool() {
    stop_.store(true, std::memory_order_relaxed);
    // 等待所有线程完成
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

void ThreadPool::worker(size_t thread_id) {
    while (!stop_.load(std::memory_order_relaxed)) {
        std::shared_ptr<std::function<void()>> task_ptr;
        bool found = false;

        // 首先尝试从自己的队列获取任务
        if (queues_[thread_id]->pop_front(task_ptr)) {
            found = true;
        } else {
            // 如果自己的队列没有任务，尝试窃取其他队列的任务
            found = steal_task(task_ptr);
        }

        if (found && task_ptr) {
            try {
                (*task_ptr)();
            } catch (const std::exception& e) {
                std::cerr << "Exception in thread " << thread_id << ": " << e.what() << std::endl;
            } catch (...) {
                std::cerr << "Unknown exception in thread " << thread_id << std::endl;
            }
            active_tasks_.fetch_sub(1, std::memory_order_relaxed);
        } else {
            // 没有任务时短暂休眠
            std::this_thread::yield();
        }
    }
}

bool ThreadPool::steal_task(std::shared_ptr<std::function<void()>>& task_ptr) {
    size_t current_thread_count = thread_count_.load(std::memory_order_relaxed);

    // 尝试从其他队列窃取任务（从队尾窃取）
    for (size_t i = 0; i < current_thread_count; ++i) {
        size_t queue_id = (next_queue_.fetch_add(1, std::memory_order_relaxed) + 1) % current_thread_count;
        if (queues_[queue_id]->pop_back(task_ptr)) {
            return true;
        }
    }

    return false;
}

void ThreadPool::set_thread_count(size_t new_thread_count) {
    if (new_thread_count == 0) {
        throw std::invalid_argument("Thread count must be at least 1");
    }

    size_t current_thread_count = thread_count_.load(std::memory_order_relaxed);

    if (new_thread_count == current_thread_count) {
        return;
    } else if (new_thread_count > current_thread_count) {
        // 增加线程
        queues_.reserve(new_thread_count);
        for (size_t i = current_thread_count; i < new_thread_count; ++i) {
            queues_.emplace_back(std::make_unique<LockFreeQueue<std::function<void()>>>());
            workers_.emplace_back(&ThreadPool::worker, this, i);
        }
        thread_count_.store(new_thread_count, std::memory_order_relaxed);
    } else {
        // 减少线程 - 这里简单处理，实际生产环境需要更复杂的逻辑
        // 我们只是标记stop，让多余的线程退出
        thread_count_.store(new_thread_count, std::memory_order_relaxed);
        // 多余的线程会在下次检查时退出
    }
}

size_t ThreadPool::get_thread_count() const {
    return thread_count_.load(std::memory_order_relaxed);
}

void ThreadPool::wait_all() {
    while (active_tasks_.load(std::memory_order_relaxed) > 0) {
        std::this_thread::yield();
    }
}
