#include "Database.h"
#include <iostream>

void Database::set(const std::string& key, const std::string& value, int seconds) {
    check_expiry(key);
    
    Value val(value);
    
    if (seconds > 0) {
        val.expiry = new ExpiryTime(std::chrono::system_clock::now() + std::chrono::seconds(seconds));
    }
    
    data_[key] = val;
}

std::string* Database::get(const std::string& key) {
    check_expiry(key);
    
    auto it = data_.find(key);
    if (it == data_.end()) {
        return nullptr;
    }
    
    if (it->second.type == ValueType::STRING) {
        return &it->second.string_val;
    }
    
    return nullptr;
}

void Database::hset(const std::string& key, const std::string& field, const std::string& value) {
    check_expiry(key);
    
    auto& val = data_[key];
    if (val.type != ValueType::HASH) {
        val = Value(HashValue());
    }
    
    val.hash_val[field] = value;
}

std::string* Database::hget(const std::string& key, const std::string& field) {
    check_expiry(key);
    
    auto it = data_.find(key);
    if (it == data_.end()) {
        return nullptr;
    }
    
    if (it->second.type == ValueType::HASH) {
        auto& hash = it->second.hash_val;
        auto hash_it = hash.find(field);
        if (hash_it != hash.end()) {
            return &hash_it->second;
        }
    }
    
    return nullptr;
}

void Database::lpush(const std::string& key, const std::string& value) {
    check_expiry(key);
    
    auto& val = data_[key];
    if (val.type != ValueType::LIST) {
        val = Value(ListValue());
    }
    
    val.list_val.insert(val.list_val.begin(), value);
}

std::vector<std::string>* Database::lrange(const std::string& key, int start, int stop) {
    check_expiry(key);
    
    auto it = data_.find(key);
    if (it == data_.end()) {
        return nullptr;
    }
    
    if (it->second.type != ValueType::LIST) {
        return nullptr;
    }
    
    auto& list = it->second.list_val;
    int size = static_cast<int>(list.size());
    
    // 处理负数索引
    if (start < 0) start += size;
    if (stop < 0) stop += size;
    
    // 边界检查
    start = std::max(0, start);
    stop = std::min(size - 1, stop);
    
    if (start > stop) {
        static std::vector<std::string> empty_list;
        return &empty_list;
    }
    
    // 由于我们不能返回局部变量的指针，我们需要修改原列表或使用静态变量
    // 这里我们选择创建一个静态变量来存储结果
    static std::vector<std::string> result;
    result.clear();
    result.insert(result.end(), list.begin() + start, list.begin() + stop + 1);
    return &result;
}

void Database::del(const std::string& key) {
    data_.erase(key);
}

bool Database::exists(const std::string& key) {
    check_expiry(key);
    return data_.find(key) != data_.end();
}

const std::unordered_map<std::string, Value>& Database::get_data() const {
    return data_;
}

void Database::check_expiry(const std::string& key) {
    auto it = data_.find(key);
    if (it != data_.end() && it->second.expiry) {
        if (std::chrono::system_clock::now() > *it->second.expiry) {
            data_.erase(it);
        }
    }
}
