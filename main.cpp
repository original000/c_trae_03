#include <iostream>
#include <string>
#include <cstdlib>
#include "src/Database.h"
#include "src/Command.h"
#include "src/AofPersistence.h"
#include "src/HttpServer.h"

int main() {
    // 打印g++版本和Windows检测
    std::cout << "g++ version: " << __GNUC__ << "." << __GNUC_MINOR__ << "." << __GNUC_PATCHLEVEL__ << std::endl;
#ifdef _WIN32
    std::cout << "Operating System: Windows" << std::endl;
#else
    std::cout << "Operating System: Linux/Unix" << std::endl;
#endif
    std::cout << std::endl;

    // 创建数据库实例
    Database db;
    
    // 创建AOF持久化实例
    const std::string aof_filename = "aof.appendonly";
    AofPersistence aof(aof_filename, db);
    
    // 从AOF文件加载数据
    std::cout << "Loading data from AOF file: " << aof_filename << std::endl;
    aof.load();
    
    // 启动AOF fsync线程
    aof.start_fsync_thread();
    
    // 创建并启动HTTP服务器
    const int port = 8080;
    HttpServer server(port, db, aof);
    server.start();
    
    std::cout << "MiniRedis Server started successfully!" << std::endl;
    std::cout << "HTTP API: http://localhost:" << port << "/cmd?cmd=SET%20key%20value" << std::endl;
    std::cout << "Press Ctrl+C to exit..." << std::endl;
    
    // 等待用户中断
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    // 清理
    server.stop();
    aof.stop_fsync_thread();
    
    return 0;
}
