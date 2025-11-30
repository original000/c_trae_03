#include <iostream>
#include <memory>
#include "server/HttpServer.h"
#include "service/ShortenService.h"
#include "storage/SqliteStorage.h"
#include "utils/Logger.h"
#include "utils/Config.h"

int main() {
  try {
      // 初始化日志
      utils::Logger::instance().init("shortener.log");

      // 加载配置
      utils::Config config;

      // 创建存储实例
      auto storage = std::make_shared<storage::SqliteStorage>(config.db_path);
      if (!storage->init()) {
          LOG_ERROR("Failed to initialize storage");
          std::cerr << "Failed to initialize storage" << std::endl;
          return 1;
      }

      // 创建服务实例
      auto service = std::make_shared<service::ShortenService>(storage);

      // 创建并启动HTTP服务器
      server::HttpServer server(config.server_address, config.server_port, service);
      std::cout << "Starting HTTP server on " << config.server_address << ":" << config.server_port << std::endl;
      server.start();
      std::cout << "HTTP server stopped" << std::endl;

  } catch (const std::exception& e) {
      std::cerr << "Error: " << e.what() << std::endl;
      return 1;
  }

  return 0;
}
