#ifndef AOFPERSISTENCE_H
#define AOFPERSISTENCE_H

#include <string>
#include <fstream>
#include <thread>
#include <atomic>
#include "Database.h"

// AOF持久化类
class AofPersistence {
public:
    AofPersistence(const std::string& filename, Database& db);
    ~AofPersistence();
    
    // 追加命令到AOF文件
    void append(const std::string& command);
    
    // 从AOF文件加载数据到数据库
    void load();
    
    // 启动fsync线程
    void start_fsync_thread();
    
    // 停止fsync线程
    void stop_fsync_thread();

private:
    std::string filename_;
    Database& db_;
    std::ofstream file_;
    std::thread fsync_thread_;
    std::atomic<bool> running_;
    std::atomic<bool> need_fsync_;
    
    // fsync线程函数
    void fsync_loop();
};

#endif // AOFPERSISTENCE_H
