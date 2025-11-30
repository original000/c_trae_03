#include "AofPersistence.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <thread>
#include <cstdio>
#include "Command.h"

AofPersistence::AofPersistence(const std::string& filename, Database& db)
    : filename_(filename), db_(db), running_(false), need_fsync_(false) {
    file_.open(filename_, std::ios::out | std::ios::app);
    if (!file_.is_open()) {
        std::cerr << "Failed to open AOF file: " << filename_ << std::endl;
    }
}

AofPersistence::~AofPersistence() {
    stop_fsync_thread();
    if (file_.is_open()) {
        file_.flush();
        file_.close();
    }
}

void AofPersistence::append(const std::string& command) {
    if (file_.is_open()) {
        file_ << command << "\n";
        need_fsync_ = true;
    }
}

void AofPersistence::load() {
    std::ifstream infile(filename_);
    if (!infile.is_open()) {
        std::cerr << "Failed to open AOF file for loading: " << filename_ << std::endl;
        return;
    }

    std::string line;
    while (std::getline(infile, line)) {
        if (line.empty()) continue;
        
        auto cmd = CommandParser::parse(line);
        if (cmd.type == CommandType::SET) {
            db_.set(cmd.key, cmd.value, cmd.expiry);
        } else if (cmd.type == CommandType::DEL) {
            db_.del(cmd.key);
        } else if (cmd.type == CommandType::HSET) {
            db_.hset(cmd.key, cmd.field, cmd.value);
        } else if (cmd.type == CommandType::LPUSH) {
            db_.lpush(cmd.key, cmd.value);
        }
    }

    infile.close();
}

void AofPersistence::start_fsync_thread() {
    if (running_) return;
    
    running_ = true;
    fsync_thread_ = std::thread(&AofPersistence::fsync_loop, this);
}

void AofPersistence::stop_fsync_thread() {
    if (!running_) return;
    
    running_ = false;
    if (fsync_thread_.joinable()) {
        fsync_thread_.join();
    }
}

void AofPersistence::fsync_loop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        if (need_fsync_ && file_.is_open()) {
            file_.flush();
            // 在Windows上，fflush之后文件内容已经写入磁盘
            need_fsync_ = false;
        }
    }
}
