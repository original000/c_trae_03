#include <iostream>
#include <cassert>
#include "src/Database.h"
#include "src/Command.h"
#include "src/AofPersistence.h"

void test_database() {
    std::cout << "Testing Database..." << std::endl;
    
    Database db;
    
    // 测试SET和GET
    db.set("name", "John");
    assert(*db.get("name") == "John");
    std::cout << "✓ SET and GET passed" << std::endl;
    
    // 测试DEL
    db.del("name");
    assert(db.get("name") == nullptr);
    std::cout << "✓ DEL passed" << std::endl;
    
    // 测试HSET和HGET
    db.hset("user", "age", "25");
    db.hset("user", "name", "John");
    assert(*db.hget("user", "age") == "25");
    assert(*db.hget("user", "name") == "John");
    std::cout << "✓ HSET and HGET passed" << std::endl;
    
    // 测试LPUSH和LRANGE
    db.lpush("numbers", "1");
    db.lpush("numbers", "2");
    db.lpush("numbers", "3");
    auto list = db.lrange("numbers", 0, -1);
    assert(list != nullptr);
    assert(list->size() == 3);
    assert((*list)[0] == "3");
    assert((*list)[1] == "2");
    assert((*list)[2] == "1");
    std::cout << "✓ LPUSH and LRANGE passed" << std::endl;
    
    // 测试过期时间
    db.set("temp", "value", 1);
    assert(*db.get("temp") == "value");
    std::this_thread::sleep_for(std::chrono::seconds(2));
    assert(db.get("temp") == nullptr);
    std::cout << "✓ Expiry passed" << std::endl;
    
    std::cout << "All Database tests passed!\n" << std::endl;
}

void test_command_parser() {
    std::cout << "Testing Command Parser..." << std::endl;
    
    // 测试SET命令解析
    auto args1 = CommandParser::parse("SET name John");
    assert(args1.type == CommandType::SET);
    assert(args1.key == "name");
    assert(args1.value == "John");
    std::cout << "✓ SET command parsing passed" << std::endl;
    
    // 测试GET命令解析
    auto args2 = CommandParser::parse("GET name");
    assert(args2.type == CommandType::GET);
    assert(args2.key == "name");
    std::cout << "✓ GET command parsing passed" << std::endl;
    
    // 测试HSET命令解析
    auto args3 = CommandParser::parse("HSET user age 25");
    assert(args3.type == CommandType::HSET);
    assert(args3.key == "user");
    assert(args3.field == "age");
    assert(args3.value == "25");
    std::cout << "✓ HSET command parsing passed" << std::endl;
    
    // 测试LPUSH命令解析
    auto args4 = CommandParser::parse("LPUSH numbers 1");
    assert(args4.type == CommandType::LPUSH);
    assert(args4.key == "numbers");
    assert(args4.value == "1");
    std::cout << "✓ LPUSH command parsing passed" << std::endl;
    
    // 测试LRANGE命令解析
    auto args5 = CommandParser::parse("LRANGE numbers 0 -1");
    assert(args5.type == CommandType::LRANGE);
    assert(args5.key == "numbers");
    assert(args5.start == 0);
    assert(args5.stop == -1);
    std::cout << "✓ LRANGE command parsing passed" << std::endl;
    
    std::cout << "All Command Parser tests passed!\n" << std::endl;
}

void test_aof_persistence() {
    std::cout << "Testing AOF Persistence..." << std::endl;
    
    // 创建临时AOF文件
    const std::string temp_aof = "test_aof.appendonly";
    
    // 第一次运行：写入数据
    { 
        Database db1;
        AofPersistence aof1(temp_aof, db1);
        
        db1.set("name", "John");
        db1.hset("user", "age", "25");
        db1.lpush("numbers", "1");
        
        aof1.append("SET name John");
        aof1.append("HSET user age 25");
        aof1.append("LPUSH numbers 1");
        aof1.append("LPUSH numbers 2");
        aof1.append("LPUSH numbers 3");
    }
    
    // 第二次运行：从AOF加载数据
    { 
        Database db2;
        AofPersistence aof2(temp_aof, db2);
        aof2.load();
        
        assert(*db2.get("name") == "John");
        assert(*db2.hget("user", "age") == "25");
        auto list = db2.lrange("numbers", 0, -1);
        assert(list != nullptr);
        assert(list->size() == 3);
        assert((*list)[0] == "3");
        assert((*list)[1] == "2");
        assert((*list)[2] == "1");
        
        std::cout << "✓ AOF persistence passed" << std::endl;
    }
    
    // 删除临时文件
    std::remove(temp_aof.c_str());
    
    std::cout << "All AOF Persistence tests passed!\n" << std::endl;
}

int main() {
    std::cout << "Running MiniRedis tests...\n" << std::endl;
    
    test_database();
    test_command_parser();
    test_aof_persistence();
    
    std::cout << "✓ All tests passed! MiniRedis is working correctly." << std::endl;
    
    return 0;
}
