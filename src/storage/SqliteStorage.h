#ifndef SQLITE_STORAGE_H
#define SQLITE_STORAGE_H

#include <sqlite3.h>
#include <string>
#include <vector>
#include <mutex>
#include "../model/ShortLink.h"
#include "../model/Stats.h"

namespace storage {

 class SqliteStorage {
 public:
  explicit SqliteStorage(const std::string& db_path);
  ~SqliteStorage();

  // 禁止拷贝和移动
  SqliteStorage(const SqliteStorage&) = delete;
  SqliteStorage& operator=(const SqliteStorage&) = delete;
  SqliteStorage(SqliteStorage&&) = delete;
  SqliteStorage& operator=(SqliteStorage&&) = delete;

  bool init();
  int64_t createShortLink(const model::ShortLink& link);
  bool getShortLinkByCode(const std::string& short_code, model::ShortLink& link);
  bool getShortLinkById(int64_t id, model::ShortLink& link);
  bool disableShortLink(int64_t id);
  bool addAccessLog(const model::AccessLog& log);
  bool getLinkStats(int64_t id, model::LinkStats& stats);

 private:
  sqlite3* db_;
  std::mutex mutex_;

  // 预编译语句
  sqlite3_stmt* stmt_create_link_;
  sqlite3_stmt* stmt_get_link_by_code_;
  sqlite3_stmt* stmt_get_link_by_id_;
  sqlite3_stmt* stmt_disable_link_;
  sqlite3_stmt* stmt_add_access_log_;
  sqlite3_stmt* stmt_get_link_stats_;
  sqlite3_stmt* stmt_get_recent_accesses_;

  bool prepareStatements();
  void finalizeStatements();
 };

} // namespace storage

#endif // SQLITE_STORAGE_H
