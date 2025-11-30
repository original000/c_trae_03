#include <gtest/gtest.h>
#include "Snowflake.h"
#include <thread>
#include <vector>
#include <unordered_set>

TEST(SnowflakeTest, BasicIdGeneration) {
    Snowflake snowflake(1, 1);
    uint64_t id = snowflake.nextId();
    EXPECT_GT(id, 0ULL);
}

TEST(SnowflakeTest, IdIncreasing) {
    Snowflake snowflake(1, 1);
    uint64_t id1 = snowflake.nextId();
    uint64_t id2 = snowflake.nextId();
    EXPECT_LT(id1, id2);
}

TEST(SnowflakeTest, MultipleIdsIncreasing) {
    Snowflake snowflake(1, 1);
    const int count = 1000;
    uint64_t lastId = 0;
    for (int i = 0; i < count; ++i) {
        uint64_t id = snowflake.nextId();
        EXPECT_GT(id, lastId);
        lastId = id;
    }
}

TEST(SnowflakeTest, ThreadSafety) {
    Snowflake snowflake(1, 1);
    const int threadCount = 10;
    const int idsPerThread = 1000;
    std::vector<std::thread> threads;
    std::unordered_set<uint64_t> ids;
    std::mutex mutex;

    for (int i = 0; i < threadCount; ++i) {
        threads.emplace_back([&]() {
            for (int j = 0; j < idsPerThread; ++j) {
                uint64_t id = snowflake.nextId();
                std::lock_guard<std::mutex> lock(mutex);
                ids.insert(id);
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    EXPECT_EQ(ids.size(), threadCount * idsPerThread);
}

TEST(SnowflakeTest, DifferentWorkerIds) {
    Snowflake snowflake1(1, 1);
    Snowflake snowflake2(2, 1);
    uint64_t id1 = snowflake1.nextId();
    uint64_t id2 = snowflake2.nextId();
    EXPECT_NE(id1, id2);
}

TEST(SnowflakeTest, DifferentDatacenterIds) {
    Snowflake snowflake1(1, 1);
    Snowflake snowflake2(1, 2);
    uint64_t id1 = snowflake1.nextId();
    uint64_t id2 = snowflake2.nextId();
    EXPECT_NE(id1, id2);
}

TEST(SnowflakeTest, InvalidWorkerId) {
    EXPECT_THROW(Snowflake snowflake(32, 1), std::invalid_argument);
    EXPECT_THROW(Snowflake snowflake(-1, 1), std::invalid_argument);
}

TEST(SnowflakeTest, InvalidDatacenterId) {
    EXPECT_THROW(Snowflake snowflake(1, 32), std::invalid_argument);
    EXPECT_THROW(Snowflake snowflake(1, -1), std::invalid_argument);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
