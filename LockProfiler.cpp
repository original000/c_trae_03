#include "LockProfiler.h"
#include <fstream>
#include <algorithm>
#include <sstream>

LockProfiler::LockProfiler() : running_(false) {}

LockProfiler::~LockProfiler() {
    Stop();
}

void LockProfiler::Start() {
    if (running_.exchange(true)) {
        return;
    }
    profilerThread_ = std::thread(&LockProfiler::ProfilerThread, this);
}

void LockProfiler::Stop() {
    if (!running_.exchange(false)) {
        return;
    }
    cv_.notify_one();
    if (profilerThread_.joinable()) {
        profilerThread_.join();
    }
}

void LockProfiler::ProfilerThread() {
    std::unique_lock<std::mutex> lock(cvMutex_);
    while (running_) {
        SampleLocks();
        // 1000Hz 采样频率，即每 1ms 采样一次
        cv_.wait_for(lock, std::chrono::milliseconds(1));
    }
}

void LockProfiler::SampleLocks() {
    // 简化实现，只统计竞争次数，不采集其他线程的调用栈
    // 这样可以避免因线程挂起和权限问题导致的程序崩溃
    std::vector<WaitingThreadInfo> currentWaitingThreads;
    {
        std::unique_lock<std::mutex> waitingThreadsLock(waitingThreadsMutex_);
        currentWaitingThreads = waitingThreads_;
    }

    for (auto& waitingThread : currentWaitingThreads) {
        std::unique_lock<std::mutex> lockMapLock(lockMapMutex_);
        auto it = lockMap_.find(waitingThread.mutex);
        if (it != lockMap_.end()) {
            // 每次采样到等待线程，竞争次数加 1
            it->second.contentionCount.fetch_add(1, std::memory_order_relaxed);
        }
    }
}

void LockProfiler::BeforeLock(std::mutex* mutex) {
    std::unique_lock<std::mutex> waitingLock(waitingThreadsMutex_);
    waitingThreads_.push_back({std::this_thread::get_id(), mutex, std::chrono::high_resolution_clock::now()});
}

void LockProfiler::AfterLock(std::mutex* mutex) {
    // 从等待列表中移除当前线程
    {
        std::unique_lock<std::mutex> waitingLock(waitingThreadsMutex_);
        auto it = std::find_if(waitingThreads_.begin(), waitingThreads_.end(),
            [&](const WaitingThreadInfo& info) {
                return info.threadId == std::this_thread::get_id() && info.mutex == mutex;
            });
        if (it != waitingThreads_.end()) {
            waitingThreads_.erase(it);
        }
    }

    // 记录当前线程持有该锁
    {
        std::unique_lock<std::mutex> threadLocksLock(threadLocksMutex_);
        threadLocks_[std::this_thread::get_id()].push_back(mutex);
    }

    // 简化实现，暂时不记录调用栈
    // 这样可以避免因 StackWalker 导致的程序崩溃
    {
        std::unique_lock<std::mutex> lockMapLock(lockMapMutex_);
        // 确保锁信息存在
        lockMap_[mutex];
    }
}

void LockProfiler::BeforeUnlock(std::mutex* mutex) {
    // 移除当前线程对该锁的持有
    {
        std::unique_lock<std::mutex> threadLocksLock(threadLocksMutex_);
        auto& locks = threadLocks_[std::this_thread::get_id()];
        auto it = std::find(locks.begin(), locks.end(), mutex);
        if (it != locks.end()) {
            locks.erase(it);
        }
    }

    // 简化实现，暂时不处理调用栈
    {
        std::unique_lock<std::mutex> lockMapLock(lockMapMutex_);
        auto itLock = lockMap_.find(mutex);
        if (itLock != lockMap_.end()) {
            std::unique_lock<std::mutex> infoLock(itLock->second.mutex);
            // 暂时不做任何操作
        }
    }
}

void LockProfiler::AfterUnlock(std::mutex* mutex) {
    // 解锁后不需要额外操作
}

void LockProfiler::OutputFlameGraph(const std::string& filename) {
    std::ofstream out(filename);
    if (!out.is_open()) {
        return;
    }

    out << "[" << std::endl;

    std::unique_lock<std::mutex> lockMapLock(lockMapMutex_);
    bool firstEntry = true;

    for (auto& pair : lockMap_) {
        auto& lockInfo = pair.second;
        std::unique_lock<std::mutex> infoLock(lockInfo.mutex);

        if (lockInfo.contentionCount.load() == 0) {
            continue;
        }

        if (!firstEntry) {
            out << "," << std::endl;
        }
        firstEntry = false;

        out << "  {" << std::endl;
        out << "    \"name\": \"lock_" << pair.first << "\"," << std::endl;
        out << "    \"value\": " << lockInfo.contentionCount.load() << "," << std::endl;
        out << "    \"children\": []" << std::endl;
        out << "  }";
    }

    out << std::endl << "]" << std::endl;
    out.close();
}
