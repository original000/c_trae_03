#include "HttpServer.h"
#include <iostream>
#include <string>
#include <cstring>
#include <thread>
#include <atomic>
#include <vector>
#include <sstream>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#endif
#include "Command.h"

// HTTP请求解析函数
std::string parse_query_param(const std::string& request, const std::string& param) {
    size_t pos = request.find("cmd=");
    if (pos == std::string::npos) {
        return "";
    }
    
    pos += 4; // 跳过"cmd="
    size_t end_pos = request.find("&", pos);
    if (end_pos == std::string::npos) {
        end_pos = request.find(" HTTP/", pos);
    }
    
    std::string value = request.substr(pos, end_pos - pos);
    
    // URL解码
    std::string decoded;
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%') {
            if (i + 2 < value.size()) {
                std::string hex = value.substr(i + 1, 2);
                char c = static_cast<char>(std::stoi(hex, nullptr, 16));
                decoded += c;
                i += 2;
            }
        } else if (value[i] == '+') {
            decoded += ' ';
        } else {
            decoded += value[i];
        }
    }
    
    return decoded;
}

// 服务器线程函数
void server_thread(int port, Database& db, AofPersistence& aof, std::atomic<bool>& running) {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed" << std::endl;
        return;
    }
#endif

    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        std::cerr << "Failed to create socket" << std::endl;
#ifdef _WIN32
        WSACleanup();
#endif
        return;
    }

    // 设置SO_REUSEADDR选项
    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<char*>(&opt), sizeof(opt)) == -1) {
        std::cerr << "Failed to set SO_REUSEADDR" << std::endl;
#ifdef _WIN32
        closesocket(server_socket);
        WSACleanup();
#else
        close(server_socket);
#endif
        return;
    }

    sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(server_socket, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) == -1) {
        std::cerr << "Failed to bind socket" << std::endl;
#ifdef _WIN32
        closesocket(server_socket);
        WSACleanup();
#else
        close(server_socket);
#endif
        return;
    }

    if (listen(server_socket, 5) == -1) {
        std::cerr << "Failed to listen on socket" << std::endl;
#ifdef _WIN32
        closesocket(server_socket);
        WSACleanup();
#else
        close(server_socket);
#endif
        return;
    }

    std::cout << "HTTP Server listening on port " << port << std::endl;

    while (running) {
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
#ifdef _WIN32
        int client_socket = accept(server_socket, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
#else
        int client_socket = accept(server_socket, reinterpret_cast<struct sockaddr*>(&client_addr), &client_len);
#endif
        
        if (client_socket == -1) {
            if (running) {
                std::cerr << "Failed to accept client connection" << std::endl;
            }
            continue;
        }

        // 处理客户端请求
        char buffer[4096];
        memset(buffer, 0, sizeof(buffer));
        
#ifdef _WIN32
        int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
#else
        int bytes_received = read(client_socket, buffer, sizeof(buffer) - 1);
#endif
        
        if (bytes_received > 0) {
            std::string request(buffer, bytes_received);
            
            // 解析命令
            std::string cmd = parse_query_param(request, "cmd");
            
            // 执行命令
            std::string response;
            if (cmd.empty()) {
                response = "HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\n\r\n";
            } else {
                auto args = CommandParser::parse(cmd);
                if (args.type != CommandType::UNKNOWN) {
                    std::string result = CommandParser::execute(args, db);
                    aof.append(cmd);
                    response = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: " + std::to_string(result.size()) + "\r\n\r\n" + result;
                } else {
                    response = "HTTP/1.1 400 Bad Request\r\nContent-Length: 11\r\n\r\nInvalid command";
                }
            }
            
            // 发送响应
#ifdef _WIN32
            send(client_socket, response.c_str(), response.size(), 0);
#else
            write(client_socket, response.c_str(), response.size());
#endif
        }
        
#ifdef _WIN32
        closesocket(client_socket);
#else
        close(client_socket);
#endif
    }

    // 清理
#ifdef _WIN32
    closesocket(server_socket);
    WSACleanup();
#else
    close(server_socket);
#endif
}

HttpServer::HttpServer(int port, Database& db, AofPersistence& aof)
    : port_(port), db_(db), aof_(aof), server_(nullptr) {
}

HttpServer::~HttpServer() {
    stop();
}

void HttpServer::start() {
    auto running = new std::atomic<bool>(true);
    auto thread = new std::thread(server_thread, port_, std::ref(db_), std::ref(aof_), std::ref(*running));
    server_ = reinterpret_cast<void*>(new std::pair<std::atomic<bool>*, std::thread*>(running, thread));
}

void HttpServer::stop() {
    if (server_) {
        auto* data = reinterpret_cast<std::pair<std::atomic<bool>*, std::thread*>*>(server_);
        *data->first = false;
        data->second->join();
        delete data->first;
        delete data->second;
        delete data;
        server_ = nullptr;
    }
}
