#include "LogFile.h"
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <tchar.h>
#else
#include <unistd.h>
#endif

LogFile::LogFile(const std::string& basename)
    : basename_(basename),
      currentSize_(0),
      lastRoll_(time(nullptr)),
      lastFlush_(time(nullptr)) {
    rollFile();
}

LogFile::~LogFile() {
    if (file_.is_open()) {
        file_.close();
    }
}

void LogFile::append(const char* logline, size_t len) {
    file_.write(logline, len);
    currentSize_ += len;

    time_t now = time(nullptr);
    // 检查是否需要轮转文件（大小超过100MB或到了新的一天）
    if (currentSize_ >= kMaxLogFileSize || now - lastRoll_ >= 86400) {
        rollFile();
    } else if (now - lastFlush_ >= 3) { // 每3秒刷新一次
        flush();
        lastFlush_ = now;
    }
}

void LogFile::flush() {
    file_.flush();
}

void LogFile::rollFile() {
    if (file_.is_open()) {
        file_.close();
    }

    time_t now = time(nullptr);
    std::string filename = getLogFileName(basename_, now);
    file_.open(filename, std::ios::app | std::ios::binary);
    if (!file_.is_open()) {
        std::cerr << "Failed to open log file: " << filename << std::endl;
        return;
    }

    currentSize_ = 0;
    lastRoll_ = now;
    lastFlush_ = now;

    // 删除7天前的旧文件
    deleteOldFiles();
}

std::string LogFile::getLogFileName(const std::string& basename, time_t now) {
    char timebuf[32];
    struct tm tm;
    localtime_s(&tm, &now);
    strftime(timebuf, sizeof(timebuf), ".%Y%m%d", &tm);
    return basename + timebuf + ".log";
}

void LogFile::deleteOldFiles() {
    std::string prefix = basename_ + ".";
    std::string suffix = ".log";

#ifdef _WIN32
    WIN32_FIND_DATA findFileData;
    HANDLE hFind = FindFirstFile(_T("*.log"), &findFileData);

    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        if (findFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            continue;
        }

        char filename[MAX_PATH];
        strcpy_s(filename, findFileData.cFileName);
        std::string strFilename(filename);

        if (strFilename.find(prefix) == 0 && strFilename.find(suffix) == strFilename.size() - suffix.size()) {
            // 提取日期部分
            std::string dateStr = strFilename.substr(prefix.size(), 8);
            if (dateStr.size() == 8) {
                try {
                    int year = std::stoi(dateStr.substr(0, 4));
                    int month = std::stoi(dateStr.substr(4, 2));
                    int day = std::stoi(dateStr.substr(6, 2));

                    struct tm tm;
                    memset(&tm, 0, sizeof(tm));
                    tm.tm_year = year - 1900;
                    tm.tm_mon = month - 1;
                    tm.tm_mday = day;
                    time_t fileTime = mktime(&tm);

                    time_t now = time(nullptr);
                    if (difftime(now, fileTime) >= kMaxLogFileAge * 86400) {
                        DeleteFile(_T(strFilename.c_str()));
                        std::cout << "Deleted old log file: " << strFilename << std::endl;
                    }
                } catch (...) {
                    // 日期格式错误，忽略
                }
            }
        }
    } while (FindNextFile(hFind, &findFileData) != 0);

    FindClose(hFind);
#else
    DIR* dir = opendir(".");
    if (dir == nullptr) {
        return;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_type != DT_REG) {
            continue;
        }

        std::string filename(entry->d_name);
        if (filename.find(prefix) == 0 && filename.find(suffix) == filename.size() - suffix.size()) {
            // 提取日期部分
            std::string dateStr = filename.substr(prefix.size(), 8);
            if (dateStr.size() == 8) {
                try {
                    int year = std::stoi(dateStr.substr(0, 4));
                    int month = std::stoi(dateStr.substr(4, 2));
                    int day = std::stoi(dateStr.substr(6, 2));

                    struct tm tm;
                    memset(&tm, 0, sizeof(tm));
                    tm.tm_year = year - 1900;
                    tm.tm_mon = month - 1;
                    tm.tm_mday = day;
                    time_t fileTime = mktime(&tm);

                    time_t now = time(nullptr);
                    if (difftime(now, fileTime) >= kMaxLogFileAge * 86400) {
                        unlink(filename.c_str());
                        std::cout << "Deleted old log file: " << filename << std::endl;
                    }
                } catch (...) {
                    // 日期格式错误，忽略
                }
            }
        }
    }

    closedir(dir);
#endif
}
