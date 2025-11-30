#include "Snowflake.h"
#include <chrono>
#include <thread>
#include <stdexcept>

Snowflake::Snowflake(int workerId, int datacenterId)
    : workerId_(workerId), datacenterId_(datacenterId) {
    if (workerId < 0 || workerId > MAX_WORKER_ID) {
        throw std::invalid_argument("workerId must be between 0 and " + std::to_string(MAX_WORKER_ID));
    }
    if (datacenterId < 0 || datacenterId > MAX_DATACENTER_ID) {
        throw std::invalid_argument("datacenterId must be between 0 and " + std::to_string(MAX_DATACENTER_ID));
    }
}

uint64_t Snowflake::nextId() {
    std::lock_guard<std::mutex> lock(mutex_);

    uint64_t timestamp = getCurrentTimestamp();

    if (timestamp < lastTimestamp_) {
        // Clock moved backwards, sleep until追上
        uint64_t sleepTime = lastTimestamp_ - timestamp;
        std::this_thread::sleep_for(std::chrono::milliseconds(sleepTime));
        timestamp = getCurrentTimestamp();
        
        // 再次检查，防止再次回拨
        if (timestamp < lastTimestamp_) {
            throw std::runtime_error("Clock moved backwards too much, cannot recover");
        }
    }

    if (timestamp == lastTimestamp_) {
        sequence_ = (sequence_ + 1ULL) & SEQUENCE_MASK;
        if (sequence_ == 0ULL) {
            // 同一毫秒内序列号用尽，等待下一毫秒
            do {
                timestamp = getCurrentTimestamp();
            } while (timestamp == lastTimestamp_);
        }
    } else {
        sequence_ = 0ULL;
    }

    lastTimestamp_ = timestamp;

    return ((timestamp - EPOCH) << TIMESTAMP_LEFT_SHIFT) |
           (static_cast<uint64_t>(datacenterId_) << DATACENTER_ID_SHIFT) |
           (static_cast<uint64_t>(workerId_) << WORKER_ID_SHIFT) |
           sequence_;
}

uint64_t Snowflake::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
}
