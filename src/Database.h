#ifndef DATABASE_H
#define DATABASE_H

#include <unordered_map>
#include <string>
#include <vector>
#include <chrono>
#include <memory>
#include <stdexcept>

// 支持的数据类型
using StringValue = std::string;
using HashValue = std::unordered_map<std::string, std::string>;
using ListValue = std::vector<std::string>;

// 数据类型枚举
enum class ValueType {
    STRING,
    HASH,
    LIST
};

// 过期时间类型
using ExpiryTime = std::chrono::time_point<std::chrono::system_clock>;

// 数据库值类型
struct Value {
    ValueType type;
    std::string string_val;
    HashValue hash_val;
    ListValue list_val;
    ExpiryTime* expiry;
    
    Value() : type(ValueType::STRING), expiry(nullptr) {}
    
    explicit Value(const std::string& s) : type(ValueType::STRING), string_val(s), expiry(nullptr) {}
    
    explicit Value(const HashValue& h) : type(ValueType::HASH), hash_val(h), expiry(nullptr) {}
    
    explicit Value(const ListValue& l) : type(ValueType::LIST), list_val(l), expiry(nullptr) {}
    
    // 拷贝构造函数
    Value(const Value& other) : type(other.type), string_val(other.string_val), hash_val(other.hash_val), list_val(other.list_val), expiry(nullptr) {
        if (other.expiry) {
            expiry = new ExpiryTime(*other.expiry);
        }
    }
    
    // 拷贝赋值运算符
    Value& operator=(const Value& other) {
        if (this == &other) return *this;
        
        type = other.type;
        string_val = other.string_val;
        hash_val = other.hash_val;
        list_val = other.list_val;
        
        // 释放原有资源
        delete expiry;
        
        // 拷贝新的过期时间
        if (other.expiry) {
            expiry = new ExpiryTime(*other.expiry);
        } else {
            expiry = nullptr;
        }
        
        return *this;
    }
    
    // 析构函数
    ~Value() {
        delete expiry;
    }
};


// 核心数据库类
class Database {
public:
    Database() = default;
    ~Database() = default;

    // 字符串操作
    void set(const std::string& key, const std::string& value, int seconds = 0);
    std::string* get(const std::string& key);
    void hset(const std::string& key, const std::string& field, const std::string& value);
    std::string* hget(const std::string& key, const std::string& field);
    void lpush(const std::string& key, const std::string& value);
    std::vector<std::string>* lrange(const std::string& key, int start, int stop);

    // 通用操作
    void del(const std::string& key);
    bool exists(const std::string& key);

    // AOF持久化需要的方法
    const std::unordered_map<std::string, Value>& get_data() const;

private:
    std::unordered_map<std::string, Value> data_;

    // 检查并删除过期键
    void check_expiry(const std::string& key);
};

#endif // DATABASE_H
