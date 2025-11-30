#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <queue>
#include <mutex>
#include <thread>
#include <fstream>
#include <condition_variable>
#include <chrono>

namespace utils {

 enum class LogLevel {
  INFO,
  WARN,
  ERROR_LEVEL
 };

 class Logger {
 public:
  static Logger& instance() {
      static Logger logger;
      return logger;
  }

  ~Logger() {
      stop();
  }

  void init(const std::string& filename) {
      filename_ = filename;
      running_ = true;
      thread_ = std::thread(&Logger::run, this);
  }

  void stop() {
      if (running_) {
          running_ = false;
          cv_.notify_one();
          if (thread_.joinable()) {
              thread_.join();
          }
      }
  }

  void log(LogLevel level, const std::string& message) {
      auto now = std::chrono::system_clock::now();
      auto time_t_now = std::chrono::system_clock::to_time_t(now);
      std::tm tm_now;
      localtime_s(&tm_now, &time_t_now);

      char time_buf[64];
      strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &tm_now);

      std::string level_str;
      switch (level) {
          case LogLevel::INFO:
              level_str = "INFO";
              break;
          case LogLevel::WARN:
              level_str = "WARN";
              break;
          case LogLevel::ERROR_LEVEL:
              level_str = "ERROR";
              break;
      }

      std::string log_line = std::string(time_buf) + " [" + level_str + "] " + message + "\n";

      std::lock_guard<std::mutex> lock(mutex_);
      queue_.push(log_line);
      cv_.notify_one();
  }

 private:
  Logger() : running_(false) {}

  void run() {
      std::ofstream file(filename_, std::ios::app);
      if (!file.is_open()) {
          return;
      }

      while (running_) {
          std::unique_lock<std::mutex> lock(mutex_);
          cv_.wait(lock, [this]() { return !queue_.empty() || !running_; });

          while (!queue_.empty()) {
              file << queue_.front();
              queue_.pop();
          }

          file.flush();
      }

      // Flush remaining logs
      while (!queue_.empty()) {
          file << queue_.front();
          queue_.pop();
      }
  }

  std::string filename_;
  std::queue<std::string> queue_;
  std::mutex mutex_;
  std::condition_variable cv_;
  std::thread thread_;
  bool running_;
 };

 #define LOG_INFO(msg) utils::Logger::instance().log(utils::LogLevel::INFO, msg)
 #define LOG_WARN(msg) utils::Logger::instance().log(utils::LogLevel::WARN, msg)
 #define LOG_ERROR(msg) utils::Logger::instance().log(utils::LogLevel::ERROR_LEVEL, msg)

} // namespace utils

#endif // LOGGER_H
