#ifndef LOCKPROFILER_H
#define LOCKPROFILER_H

#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>
#include <string>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include "StackWalker.h"

struct LockInfo {
    std::atomic<long long> contentionCount; // 竞争次数
    std::atomic<long long> totalWaitTime;   // 总等待时间（纳秒）
    std::unordered_map<std::thread::id, std::vector<uintptr_t>> ownerStacks; // 持有者调用栈
    std::mutex mutex; // 保护 ownerStacks
};

class LockProfiler {
public:
    static LockProfiler& Instance() {
        static LockProfiler instance;
        return instance;
    }

    void Start();
    void Stop();
    void OutputFlameGraph(const std::string& filename);

    // 锁相关的钩子函数
    void BeforeLock(std::mutex* mutex);
    void AfterLock(std::mutex* mutex);
    void BeforeUnlock(std::mutex* mutex);
    void AfterUnlock(std::mutex* mutex);

private:
    LockProfiler();
    ~LockProfiler();

    void ProfilerThread();
    void SampleLocks();

    std::atomic<bool> running_;
    std::thread profilerThread_;
    std::condition_variable cv_;
    std::mutex cvMutex_;

    // 锁地址到锁信息的映射
    std::unordered_map<std::mutex*, LockInfo> lockMap_;
    std::mutex lockMapMutex_;

    // 线程到当前持有的锁的映射
    std::unordered_map<std::thread::id, std::vector<std::mutex*>> threadLocks_;
    std::mutex threadLocksMutex_;

    // 等待锁的线程信息
    struct WaitingThreadInfo {
        std::thread::id threadId;
        std::mutex* mutex;
        std::chrono::high_resolution_clock::time_point waitStart;
    };
    std::vector<WaitingThreadInfo> waitingThreads_;
    std::mutex waitingThreadsMutex_;
};

// 用于替换 std::mutex 的包装类
class ProfiledMutex {
public:
    ProfiledMutex() = default;
    ~ProfiledMutex() = default;

    void lock() {
        LockProfiler::Instance().BeforeLock(&mutex_);
        mutex_.lock();
        LockProfiler::Instance().AfterLock(&mutex_);
    }

    void unlock() {
        LockProfiler::Instance().BeforeUnlock(&mutex_);
        mutex_.unlock();
        LockProfiler::Instance().AfterUnlock(&mutex_);
    }

    bool try_lock() {
        if (mutex_.try_lock()) {
            LockProfiler::Instance().AfterLock(&mutex_);
            return true;
        }
        return false;
    }

private:
    std::mutex mutex_;
};

#endif // LOCKPROFILER_H