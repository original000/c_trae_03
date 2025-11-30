#ifndef LOGSTREAM_H
#define LOGSTREAM_H

#include <string>
#include <sstream>
#include <cstring>
#include <type_traits>

class LogStream {
public:
    LogStream() = default;
    ~LogStream() = default;

    // 禁用拷贝构造和赋值
    LogStream(const LogStream&) = delete;
    LogStream& operator=(const LogStream&) = delete;

    // 基础类型重载
    LogStream& operator<<(bool val) {
        oss_ << (val ? "true" : "false");
        return *this;
    }

    LogStream& operator<<(short val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(unsigned short val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(int val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(unsigned int val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(long val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(unsigned long val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(long long val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(unsigned long long val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(float val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(double val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(long double val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(const void* val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(char val) {
        oss_ << val;
        return *this;
    }

    LogStream& operator<<(const char* val) {
        if (val) {
            oss_ << val;
        } else {
            oss_ << "(null)";
        }
        return *this;
    }

    LogStream& operator<<(const std::string& val) {
        oss_ << val;
        return *this;
    }

    // 获取字符串
    std::string str() const {
        return oss_.str();
    }

    // 清空
    void clear() {
        oss_.str("");
        oss_.clear();
    }

private:
    std::ostringstream oss_;
};

#endif // LOGSTREAM_H
