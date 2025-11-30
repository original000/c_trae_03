#ifndef LOGFILE_H
#define LOGFILE_H

#include <string>
#include <fstream>
#include <ctime>

const size_t kMaxLogFileSize = 100 * 1024 * 1024; // 100MB
const int kMaxLogFileAge = 7; // 保留7天

class LogFile {
public:
    LogFile(const std::string& basename);
    ~LogFile();

    // 禁用拷贝构造和赋值
    LogFile(const LogFile&) = delete;
    LogFile& operator=(const LogFile&) = delete;

    void append(const char* logline, size_t len);
    void flush();

private:
    void rollFile();
    std::string getLogFileName(const std::string& basename, time_t now);
    void deleteOldFiles();

    std::string basename_;
    std::ofstream file_;
    size_t currentSize_;
    time_t lastRoll_;
    time_t lastFlush_;
};

#endif // LOGFILE_H
