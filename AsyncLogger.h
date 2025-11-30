#ifndef ASYNCLOGGER_H
#define ASYNCLOGGER_H

#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include "LogStream.h"
#include "LogFile.h"

const size_t kQueueSize = 8192; // 环形队列大小
const int kFlushInterval = 3; // 3秒自动刷新

class AsyncLogger {
public:
    AsyncLogger(const std::string& basename);
    ~AsyncLogger();

    // 禁用拷贝构造和赋值
    AsyncLogger(const AsyncLogger&) = delete;
    AsyncLogger& operator=(const AsyncLogger&) = delete;

    void start();
    void stop();
    void append(const char* logline, size_t len);

private:
    void threadFunc();
    bool isFull() const;
    bool isEmpty() const;

    std::string basename_;
    std::atomic<bool> running_;
    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable cond_;

    // lock-free环形队列
    char* buffer_;
    size_t head_; // 生产者写入位置
    size_t tail_; // 消费者读取位置
    const size_t queueSize_;

    LogFile logFile_;
};

// 日志级别
enum LogLevel {
    INFO,
    WARN,
    ERROR
};

// 日志宏
#define LOG_INFO(logger, ...) \
    do { \
        LogStream os; \
        os << __VA_ARGS__; \
        logger->append(os.str().c_str(), os.str().size()); \
    } while(0)

#define LOG_WARN(logger, ...) \
    do { \
        LogStream os; \
        os << __VA_ARGS__; \
        logger->append(os.str().c_str(), os.str().size()); \
    } while(0)

#define LOG_ERROR(logger, ...) \
    do { \
        LogStream os; \
        os << __VA_ARGS__; \
        logger->append(os.str().c_str(), os.str().size()); \
    } while(0)

#endif // ASYNCLOGGER_H
