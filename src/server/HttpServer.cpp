#include "HttpServer.h"
#include "../httplib.h"
#include "../utils/Logger.h"
#include "../model/Stats.h"
#include <nlohmann/json.hpp>
#include <chrono>
#include <sstream>

using json = nlohmann::json;

namespace server {

 HttpServer::HttpServer(const std::string& address, int port, std::shared_ptr<service::ShortenService> service)
     : address_(address),
       port_(port),
       service_(std::move(service)) {
 }

 void HttpServer::start() {
  httplib::Server svr;

  // 设置线程池大小（cpp-httplib 0.12.0版本不支持此方法）

  // POST /api/v1/shorten - 创建短链接
  svr.Post("/api/v1/shorten", [this](const httplib::Request& req, httplib::Response& res) {
      try {
          auto json_body = json::parse(req.body);

          std::string long_url = json_body.value("long_url", "");
          std::string custom_alias = json_body.value("custom_alias", "");
          int expire_seconds = json_body.value("expire_seconds", 0);

          if (long_url.empty()) {
              res.status = 400;
              res.set_content(json{{"error", "Long URL is required"}}.dump(), "application/json");
              return;
          }

          int64_t link_id; std::string short_code; std::tie(link_id, short_code) = service_->createShortLink(long_url, custom_alias, expire_seconds);

          if (link_id == -1) {
              res.status = 400;
              res.set_content(json{{"error", short_code}}.dump(), "application/json");
              return;
          }

          std::string short_url = "http://" + address_ + ":" + std::to_string(port_) + "/s/" + short_code;

          res.status = 201;
          res.set_content(json{{"id", link_id}, {"short_code", short_code}, {"short_url", short_url}, {"long_url", long_url}}.dump(), "application/json");
      } catch (const json::parse_error& e) {
          res.status = 400;
          res.set_content(json{{"error", "Invalid JSON format"}}.dump(), "application/json");
      } catch (const std::exception& e) {
          res.status = 500;
          res.set_content(json{{"error", "Internal server error"}}.dump(), "application/json");
          LOG_ERROR("Error in /api/v1/shorten: " + std::string(e.what()));
      }
  });

  // GET /s/{code} - 302重定向
  svr.Get(R"(/s/([a-zA-Z0-9]+))", [this](const httplib::Request& req, httplib::Response& res) {
      try {
          std::string short_code = req.matches[1];
          std::string ip = req.remote_addr;
          std::string user_agent = req.get_header_value("User-Agent");

          bool found; std::string long_url; std::tie(found, long_url) = service_->getLongUrl(short_code, ip, user_agent);

          if (found) {
              res.status = 302;
              res.set_header("Location", long_url);
          } else {
              res.status = 404;
              res.set_content(json{{"error", "Short link not found or expired"}}.dump(), "application/json");
          }
      } catch (const std::exception& e) {
          res.status = 500;
          res.set_content(json{{"error", "Internal server error"}}.dump(), "application/json");
          LOG_ERROR("Error in /s/{code}: " + std::string(e.what()));
      }
  });

  // GET /api/v1/links/{id}/stats - 获取链接统计信息
  svr.Get(R"(/api/v1/links/([0-9]+)/stats)", [this](const httplib::Request& req, httplib::Response& res) {
      try {
          int64_t link_id = std::stoll(req.matches[1]);
          model::LinkStats stats;

          if (!service_->getLinkStats(link_id, stats)) {
              res.status = 404;
              res.set_content(json{{"error", "Link not found"}}.dump(), "application/json");
              return;
          }

          // 格式化时间
          auto format_time = [](const std::chrono::system_clock::time_point& time_point) -> std::string {
              auto time_t_time = std::chrono::system_clock::to_time_t(time_point);
              std::tm tm_time;
              localtime_s(&tm_time, &time_t_time);
              char time_buf[64];
              strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &tm_time);
              return std::string(time_buf);
          };

          // 构建响应JSON
          json response;
          response["id"] = stats.link.id;
          response["short_code"] = stats.link.short_code;
          response["long_url"] = stats.link.long_url;
          response["custom_alias"] = stats.link.custom_alias;
          response["created_at"] = format_time(stats.link.created_at);
          if (stats.link.expire_at != std::chrono::system_clock::time_point()) {
              response["expire_at"] = format_time(stats.link.expire_at);
          } else {
              response["expire_at"] = nullptr;
          }
          response["disabled"] = stats.link.disabled;
          response["total_accesses"] = stats.total_accesses;

          json recent_accesses = json::array();
          for (const auto& log : stats.recent_accesses) {
              json access_log;
              access_log["ip"] = log.ip;
              access_log["user_agent"] = log.user_agent;
              access_log["accessed_at"] = format_time(log.accessed_at);
              recent_accesses.push_back(access_log);
          }
          response["recent_accesses"] = recent_accesses;

          res.status = 200;
          res.set_content(response.dump(), "application/json");
      } catch (const std::invalid_argument& e) {
          res.status = 400;
          res.set_content(json{{"error", "Invalid link ID"}}.dump(), "application/json");
      } catch (const std::exception& e) {
          res.status = 500;
          res.set_content(json{{"error", "Internal server error"}}.dump(), "application/json");
          LOG_ERROR("Error in /api/v1/links/{id}/stats: " + std::string(e.what()));
      }
  });

  // POST /api/v1/links/{id}/disable - 禁用链接
  svr.Post(R"(/api/v1/links/([0-9]+)/disable)", [this](const httplib::Request& req, httplib::Response& res) {
      try {
          int64_t link_id = std::stoll(req.matches[1]);

          if (!service_->disableShortLink(link_id)) {
              res.status = 404;
              res.set_content(json{{"error", "Link not found"}}.dump(), "application/json");
              return;
          }

          res.status = 200;
          res.set_content(json{{"success", true}, {"message", "Link disabled successfully"}}.dump(), "application/json");
      } catch (const std::invalid_argument& e) {
          res.status = 400;
          res.set_content(json{{"error", "Invalid link ID"}}.dump(), "application/json");
      } catch (const std::exception& e) {
          res.status = 500;
          res.set_content(json{{"error", "Internal server error"}}.dump(), "application/json");
          LOG_ERROR("Error in /api/v1/links/{id}/disable: " + std::string(e.what()));
      }
  });

  // 打印启动信息
  LOG_INFO("Short Link Service running on http://" + address_ + ":" + std::to_string(port_));
  LOG_INFO("访问 http://127.0.0.1:" + std::to_string(port_) + "/s/abc123 能 302 跳转");

  // 启动服务器
  std::cout << "Calling svr.listen(" << address_.c_str() << ", " << port_ << ")" << std::endl;
  bool success = svr.listen(address_.c_str(), port_);
  if (success) {
      std::cout << "Server started successfully" << std::endl;
  } else {
      std::cout << "Server failed to start" << std::endl;
  }
 }

} // namespace server
