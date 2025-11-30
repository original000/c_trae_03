#ifndef SNOWFLAKE_H
#define SNOWFLAKE_H

#include <cstdint>
#include <mutex>
#include <stdexcept>

class Snowflake {
public:
    Snowflake(int workerId, int datacenterId);
    ~Snowflake() = default;

    Snowflake(const Snowflake&) = delete;
    Snowflake& operator=(const Snowflake&) = delete;
    Snowflake(Snowflake&&) = delete;
    Snowflake& operator=(Snowflake&&) = delete;

    uint64_t nextId();

private:
    static const uint64_t EPOCH = 1609459200000ULL; // 2021-01-01 00:00:00 UTC
    static const uint64_t WORKER_ID_BITS = 5ULL;
    static const uint64_t DATACENTER_ID_BITS = 5ULL;
    static const uint64_t SEQUENCE_BITS = 12ULL;

    static const uint64_t MAX_WORKER_ID = (1ULL << WORKER_ID_BITS) - 1ULL;
    static const uint64_t MAX_DATACENTER_ID = (1ULL << DATACENTER_ID_BITS) - 1ULL;

    static const uint64_t WORKER_ID_SHIFT = SEQUENCE_BITS;
    static const uint64_t DATACENTER_ID_SHIFT = SEQUENCE_BITS + WORKER_ID_BITS;
    static const uint64_t TIMESTAMP_LEFT_SHIFT = SEQUENCE_BITS + WORKER_ID_BITS + DATACENTER_ID_BITS;
    static const uint64_t SEQUENCE_MASK = (1ULL << SEQUENCE_BITS) - 1ULL;

    uint64_t getCurrentTimestamp();

    const int workerId_;
    const int datacenterId_;

    std::mutex mutex_;
    uint64_t lastTimestamp_ = 0ULL;
    uint64_t sequence_ = 0ULL;
};

#endif // SNOWFLAKE_H
