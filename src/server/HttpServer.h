#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <string>
#include <memory>
#include "../service/ShortenService.h"

namespace server {

 class HttpServer {
 public:
  HttpServer(const std::string& address, int port, std::shared_ptr<service::ShortenService> service);
  ~HttpServer() = default;

  // 禁止拷贝和移动
  HttpServer(const HttpServer&) = delete;
  HttpServer& operator=(const HttpServer&) = delete;
  HttpServer(HttpServer&&) = delete;
  HttpServer& operator=(HttpServer&&) = delete;

  void start();

 private:
  std::string address_;
  int port_;
  std::shared_ptr<service::ShortenService> service_;
 };

} // namespace server

#endif // HTTP_SERVER_H
