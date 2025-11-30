#ifndef CONFIG_H
#define CONFIG_H

#include <string>

namespace utils {

 struct Config {
  std::string server_address = "0.0.0.0";
  int server_port = 8081;
  std::string db_path = "./shortener.db";
  size_t cache_capacity = 10000;
  int thread_pool_size = 16;
 };

} // namespace utils

#endif // CONFIG_H
