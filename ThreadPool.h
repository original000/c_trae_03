#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <vector>
#include <thread>
#include <future>
#include <functional>
#include <atomic>
#include <memory>
#include "LockFreeQueue.h"

class ThreadPool {
public:
    explicit ThreadPool(size_t thread_count = std::thread::hardware_concurrency());
    ~ThreadPool();

    // 禁止拷贝和移动
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&&) = delete;
    ThreadPool& operator=(ThreadPool&&) = delete;

    // 提交单个任务
    template <typename F, typename... Args>
    auto submit(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type>;

    // 批量提交任务
    template <typename F, typename... Args>
    auto submit_batch(size_t count, F&& f, Args&&... args) -> std::vector<std::future<typename std::result_of<F(Args...)>::type>>;

    // 设置线程数量
    void set_thread_count(size_t new_thread_count);

    // 获取当前线程数量
    size_t get_thread_count() const;

    // 等待所有任务完成
    void wait_all();

private:
    // 工作线程函数
    void worker(size_t thread_id);

    // 窃取任务
    bool steal_task(std::shared_ptr<std::function<void()>>& task_ptr);

    std::vector<std::thread> workers_;
    std::vector<std::unique_ptr<LockFreeQueue<std::function<void()>>>> queues_;
    std::atomic<size_t> thread_count_;
    std::atomic<bool> stop_;
    std::atomic<size_t> active_tasks_;
    std::atomic<size_t> next_queue_;
};

// 模板函数实现

// 提交单个任务
template <typename F, typename... Args>
auto ThreadPool::submit(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type> {
    using return_type = typename std::result_of<F(Args...)>::type;

    auto task = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );

    std::future<return_type> res = task->get_future();

    // 选择一个队列提交任务
    size_t queue_id = next_queue_.fetch_add(1, std::memory_order_relaxed) % thread_count_;
    queues_[queue_id]->push_back([task]() { (*task)(); });
    active_tasks_.fetch_add(1, std::memory_order_relaxed);

    return res;
}

// 批量提交任务
template <typename F, typename... Args>
auto ThreadPool::submit_batch(size_t count, F&& f, Args&&... args) -> std::vector<std::future<typename std::result_of<F(Args...)>::type>> {
    using return_type = typename std::result_of<F(Args...)>::type;
    std::vector<std::future<return_type>> futures;
    futures.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        futures.push_back(submit(f, args...));
    }

    return futures;
}

#endif // THREAD_POOL_H
