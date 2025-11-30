#include "AsyncLogger.h"
#include <iostream>
#include <cstring>
#include <chrono>

AsyncLogger::AsyncLogger(const std::string& basename)
    : basename_(basename),
      running_(false),
      buffer_(new char[kQueueSize]),
      head_(0),
      tail_(0),
      queueSize_(kQueueSize),
      logFile_(basename_) {
}

AsyncLogger::~AsyncLogger() {
    stop();
    delete[] buffer_;
}

void AsyncLogger::start() {
    running_ = true;
    thread_ = std::thread(&AsyncLogger::threadFunc, this);
}

void AsyncLogger::stop() {
    running_ = false;
    cond_.notify_one();
    if (thread_.joinable()) {
        thread_.join();
    }
}

void AsyncLogger::append(const char* logline, size_t len) {
    if (!running_) {
        return;
    }

    // 构造完整的日志行，包含时间戳和级别
    time_t now = time(nullptr);
    struct tm tm;
    localtime_s(&tm, &now);
    char timebuf[32];
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S.", &tm);

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count() % 1000;

    char logbuf[1024];
    int n = snprintf(logbuf, sizeof(logbuf), "%s%03lld [INFO] %s\n", timebuf, ms, logline);

    // 写入环形队列
    std::unique_lock<std::mutex> lock(mutex_);
    while (isFull()) {
        cond_.wait(lock);
    }

    size_t writeSize = std::min(static_cast<size_t>(n), queueSize_ - head_);
    memcpy(buffer_ + head_, logbuf, writeSize);
    head_ = (head_ + writeSize) % queueSize_;

    if (static_cast<size_t>(n) > writeSize) {
        size_t remaining = static_cast<size_t>(n) - writeSize;
        memcpy(buffer_ + head_, logbuf + writeSize, remaining);
        head_ = (head_ + remaining) % queueSize_;
    }

    cond_.notify_one();
}

void AsyncLogger::threadFunc() {
    while (running_) {
        std::unique_lock<std::mutex> lock(mutex_);
        while (isEmpty() && running_) {
            cond_.wait_for(lock, std::chrono::seconds(kFlushInterval));
        }

        if (!running_) {
            break;
        }

        // 读取队列中的数据
        std::vector<char> data;
        if (tail_ < head_) {
            data.resize(head_ - tail_);
            memcpy(data.data(), buffer_ + tail_, data.size());
            tail_ = head_;
        } else if (tail_ > head_) {
            data.resize(queueSize_ - tail_);
            memcpy(data.data(), buffer_ + tail_, data.size());
            data.resize(data.size() + head_);
            memcpy(data.data() + (queueSize_ - tail_), buffer_, head_);
            tail_ = head_;
        }

        lock.unlock();

        // 写入日志文件
        if (!data.empty()) {
            logFile_.append(data.data(), data.size());
        }

        // 定期刷新
        logFile_.flush();
    }

    // 退出前刷新剩余数据
    std::unique_lock<std::mutex> lock(mutex_);
    if (tail_ < head_) {
        logFile_.append(buffer_ + tail_, head_ - tail_);
    } else if (tail_ > head_) {
        logFile_.append(buffer_ + tail_, queueSize_ - tail_);
        logFile_.append(buffer_, head_);
    }
    lock.unlock();

    logFile_.flush();
}

bool AsyncLogger::isFull() const {
    return (head_ + 1) % queueSize_ == tail_;
}

bool AsyncLogger::isEmpty() const {
    return head_ == tail_;
}
