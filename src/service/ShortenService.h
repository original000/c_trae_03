#ifndef SHORTEN_SERVICE_H
#define SHORTEN_SERVICE_H

#include <string>
#include <memory>
#include "../storage/SqliteStorage.h"
#include "../cache/LRUCache.h"
#include "../model/ShortLink.h"
#include "../model/Stats.h"

namespace service {

 class ShortenService {
 public:
  explicit ShortenService(std::shared_ptr<storage::SqliteStorage> storage);
  ~ShortenService() = default;

  // 禁止拷贝和移动
  ShortenService(const ShortenService&) = delete;
  ShortenService& operator=(const ShortenService&) = delete;
  ShortenService(ShortenService&&) = delete;
  ShortenService& operator=(ShortenService&&) = delete;

  std::pair<int64_t, std::string> createShortLink(const std::string& long_url, 
                                                 const std::string& custom_alias = "",
                                                 int expire_seconds = 0);
  std::pair<bool, std::string> getLongUrl(const std::string& short_code, 
                                          const std::string& ip = "",
                                          const std::string& user_agent = "");
  bool disableShortLink(int64_t id);
  bool getLinkStats(int64_t id, model::LinkStats& stats);

 private:
  std::string generateShortCode(int64_t id);
  bool isShortCodeAvailable(const std::string& short_code);

  std::shared_ptr<storage::SqliteStorage> storage_;
  cache::LRUCache<std::string, std::string> cache_;
 };

} // namespace service

#endif // SHORTEN_SERVICE_H
