#ifndef HTTPSERVER_H
#define HTTPSERVER_H

#include <string>
#include <functional>
#include "Database.h"
#include "AofPersistence.h"

// HTTP服务器类
class HttpServer {
public:
    HttpServer(int port, Database& db, AofPersistence& aof);
    ~HttpServer();
    
    // 启动服务器
    void start();
    
    // 停止服务器
    void stop();

private:
    int port_;
    Database& db_;
    AofPersistence& aof_;
    void* server_; // 隐藏具体实现
    
    // 处理HTTP请求
    static void handle_request(void* cls, void* request, void* response);
};

#endif // HTTPSERVER_H
