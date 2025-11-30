#include "SqliteStorage.h"
#include "../utils/Logger.h"
#include <chrono>
#include <sstream>

namespace storage {

 SqliteStorage::SqliteStorage(const std::string& db_path) 
     : db_(nullptr),
       stmt_create_link_(nullptr),
       stmt_get_link_by_code_(nullptr),
       stmt_get_link_by_id_(nullptr),
       stmt_disable_link_(nullptr),
       stmt_add_access_log_(nullptr),
       stmt_get_link_stats_(nullptr),
       stmt_get_recent_accesses_(nullptr) {
  int rc = sqlite3_open(db_path.c_str(), &db_);
  if (rc != SQLITE_OK) {
      LOG_ERROR("Cannot open database: " + std::string(sqlite3_errmsg(db_)));
      sqlite3_close(db_);
      db_ = nullptr;
  }
 }

 SqliteStorage::~SqliteStorage() {
  finalizeStatements();
  if (db_) {
      sqlite3_close(db_);
  }
 }

 bool SqliteStorage::init() {
  if (!db_) {
      return false;
  }

  std::lock_guard<std::mutex> lock(mutex_);

  // 创建links表
  const char* create_links_table = R"(
      CREATE TABLE IF NOT EXISTS links (
          id INTEGER PRIMARY KEY AUTOINCREMENT,
          short_code TEXT UNIQUE NOT NULL,
          long_url TEXT NOT NULL,
          custom_alias TEXT,
          created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
          expire_at DATETIME,
          disabled INTEGER NOT NULL DEFAULT 0
      );
  )";

  char* errmsg = nullptr;
  int rc = sqlite3_exec(db_, create_links_table, nullptr, nullptr, &errmsg);
  if (rc != SQLITE_OK) {
      LOG_ERROR("Cannot create links table: " + std::string(errmsg));
      sqlite3_free(errmsg);
      return false;
  }

  // 创建access_logs表
  const char* create_access_logs_table = R"(
      CREATE TABLE IF NOT EXISTS access_logs (
          id INTEGER PRIMARY KEY AUTOINCREMENT,
          link_id INTEGER NOT NULL,
          ip TEXT NOT NULL,
          user_agent TEXT,
          accessed_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
          FOREIGN KEY (link_id) REFERENCES links(id)
      );
  )";

  rc = sqlite3_exec(db_, create_access_logs_table, nullptr, nullptr, &errmsg);
  if (rc != SQLITE_OK) {
      LOG_ERROR("Cannot create access_logs table: " + std::string(errmsg));
      sqlite3_free(errmsg);
      return false;
  }

  // 准备预编译语句
  if (!prepareStatements()) {
      return false;
  }

  return true;
 }

 bool SqliteStorage::prepareStatements() {
  // stmt_create_link_
  const char* sql_create_link = "INSERT INTO links (short_code, long_url, custom_alias, expire_at) VALUES (?, ?, ?, ?);";
  int rc = sqlite3_prepare_v2(db_, sql_create_link, -1, &stmt_create_link_, nullptr);
  if (rc != SQLITE_OK) {
      LOG_ERROR("Cannot prepare create_link statement: " + std::string(sqlite3_errmsg(db_)));
      return false;
  }

  // stmt_get_link_by_code_
  const char* sql_get_link_by_code = "SELECT id, long_url, custom_alias, created_at, expire_at, disabled FROM links WHERE short_code = ?;";
  rc = sqlite3_prepare_v2(db_, sql_get_link_by_code, -1, &stmt_get_link_by_code_, nullptr);
  if (rc != SQLITE_OK) {
      LOG_ERROR("Cannot prepare get_link_by_code statement: " + std::string(sqlite3_errmsg(db_)));
      return false;
  }

  // stmt_get_link_by_id_
  const char* sql_get_link_by_id = "SELECT short_code, long_url, custom_alias, created_at, expire_at, disabled FROM links WHERE id = ?;";
  rc = sqlite3_prepare_v2(db_, sql_get_link_by_id, -1, &stmt_get_link_by_id_, nullptr);
  if (rc != SQLITE_OK) {
      LOG_ERROR("Cannot prepare get_link_by_id statement: " + std::string(sqlite3_errmsg(db_)));
      return false;
  }

  // stmt_disable_link_
  const char* sql_disable_link = "UPDATE links SET disabled = 1 WHERE id = ?;";
  rc = sqlite3_prepare_v2(db_, sql_disable_link, -1, &stmt_disable_link_, nullptr);
  if (rc != SQLITE_OK) {
      LOG_ERROR("Cannot prepare disable_link statement: " + std::string(sqlite3_errmsg(db_)));
      return false;
  }

  // stmt_add_access_log_
  const char* sql_add_access_log = "INSERT INTO access_logs (link_id, ip, user_agent) VALUES (?, ?, ?);";
  rc = sqlite3_prepare_v2(db_, sql_add_access_log, -1, &stmt_add_access_log_, nullptr);
  if (rc != SQLITE_OK) {
      LOG_ERROR("Cannot prepare add_access_log statement: " + std::string(sqlite3_errmsg(db_)));
      return false;
  }

  // stmt_get_link_stats_
  const char* sql_get_link_stats = "SELECT COUNT(*) FROM access_logs WHERE link_id = ?;";
  rc = sqlite3_prepare_v2(db_, sql_get_link_stats, -1, &stmt_get_link_stats_, nullptr);
  if (rc != SQLITE_OK) {
      LOG_ERROR("Cannot prepare get_link_stats statement: " + std::string(sqlite3_errmsg(db_)));
      return false;
  }

  // stmt_get_recent_accesses_
  const char* sql_get_recent_accesses = "SELECT ip, user_agent, accessed_at FROM access_logs WHERE link_id = ? ORDER BY accessed_at DESC LIMIT 20;";
  rc = sqlite3_prepare_v2(db_, sql_get_recent_accesses, -1, &stmt_get_recent_accesses_, nullptr);
  if (rc != SQLITE_OK) {
      LOG_ERROR("Cannot prepare get_recent_accesses statement: " + std::string(sqlite3_errmsg(db_)));
      return false;
  }

  return true;
 }

 void SqliteStorage::finalizeStatements() {
  if (stmt_create_link_) sqlite3_finalize(stmt_create_link_);
  if (stmt_get_link_by_code_) sqlite3_finalize(stmt_get_link_by_code_);
  if (stmt_get_link_by_id_) sqlite3_finalize(stmt_get_link_by_id_);
  if (stmt_disable_link_) sqlite3_finalize(stmt_disable_link_);
  if (stmt_add_access_log_) sqlite3_finalize(stmt_add_access_log_);
  if (stmt_get_link_stats_) sqlite3_finalize(stmt_get_link_stats_);
  if (stmt_get_recent_accesses_) sqlite3_finalize(stmt_get_recent_accesses_);
 }

 int64_t SqliteStorage::createShortLink(const model::ShortLink& link) {
  if (!db_ || !stmt_create_link_) {
      return -1;
  }

  std::lock_guard<std::mutex> lock(mutex_);

  // 绑定参数
  sqlite3_bind_text(stmt_create_link_, 1, link.short_code.c_str(), -1, SQLITE_STATIC);
  sqlite3_bind_text(stmt_create_link_, 2, link.long_url.c_str(), -1, SQLITE_STATIC);

  if (link.custom_alias.empty()) {
      sqlite3_bind_null(stmt_create_link_, 3);
  } else {
      sqlite3_bind_text(stmt_create_link_, 3, link.custom_alias.c_str(), -1, SQLITE_STATIC);
  }

  auto expire_time_t = std::chrono::system_clock::to_time_t(link.expire_at);
  if (expire_time_t == 0) {
      sqlite3_bind_null(stmt_create_link_, 4);
  } else {
      std::tm tm_expire;
      localtime_s(&tm_expire, &expire_time_t);
      char time_buf[64];
      strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &tm_expire);
      sqlite3_bind_text(stmt_create_link_, 4, time_buf, -1, SQLITE_STATIC);
  }

  // 执行语句
  int rc = sqlite3_step(stmt_create_link_);
  int64_t last_id = -1;

  if (rc == SQLITE_DONE) {
      last_id = sqlite3_last_insert_rowid(db_);
  } else {
      LOG_ERROR("Cannot create short link: " + std::string(sqlite3_errmsg(db_)));
  }

  // 重置语句
  sqlite3_reset(stmt_create_link_);
  sqlite3_clear_bindings(stmt_create_link_);

  return last_id;
 }

 bool SqliteStorage::getShortLinkByCode(const std::string& short_code, model::ShortLink& link) {
  if (!db_ || !stmt_get_link_by_code_) {
      return false;
  }

  std::lock_guard<std::mutex> lock(mutex_);

  // 绑定参数
  sqlite3_bind_text(stmt_get_link_by_code_, 1, short_code.c_str(), -1, SQLITE_STATIC);

  // 执行语句
  int rc = sqlite3_step(stmt_get_link_by_code_);
  bool found = false;

  if (rc == SQLITE_ROW) {
      link.id = sqlite3_column_int64(stmt_get_link_by_code_, 0);
      link.short_code = short_code;
      link.long_url = reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_link_by_code_, 1));
      link.custom_alias = sqlite3_column_text(stmt_get_link_by_code_, 2) ? 
          reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_link_by_code_, 2)) : "";

      // 解析created_at
      const char* created_at_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_link_by_code_, 3));
      if (created_at_str) {
          std::tm tm_created = {};
          int year, month, day, hour, minute, second;
          sscanf(created_at_str, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second);
          tm_created.tm_year = year - 1900;
          tm_created.tm_mon = month - 1;
          tm_created.tm_mday = day;
          tm_created.tm_hour = hour;
          tm_created.tm_min = minute;
          tm_created.tm_sec = second;
          link.created_at = std::chrono::system_clock::from_time_t(std::mktime(&tm_created));
      }

      // 解析expire_at
      const char* expire_at_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_link_by_code_, 4));
      if (expire_at_str) {
          std::tm tm_expire = {};
          int year, month, day, hour, minute, second;
          sscanf(expire_at_str, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second);
          tm_expire.tm_year = year - 1900;
          tm_expire.tm_mon = month - 1;
          tm_expire.tm_mday = day;
          tm_expire.tm_hour = hour;
          tm_expire.tm_min = minute;
          tm_expire.tm_sec = second;
          link.expire_at = std::chrono::system_clock::from_time_t(std::mktime(&tm_expire));
      } else {
          link.expire_at = std::chrono::system_clock::time_point();
      }

      link.disabled = sqlite3_column_int(stmt_get_link_by_code_, 5) != 0;
      found = true;
  }

  // 重置语句
  sqlite3_reset(stmt_get_link_by_code_);
  sqlite3_clear_bindings(stmt_get_link_by_code_);

  return found;
 }

 bool SqliteStorage::getShortLinkById(int64_t id, model::ShortLink& link) {
  if (!db_ || !stmt_get_link_by_id_) {
      return false;
  }

  std::lock_guard<std::mutex> lock(mutex_);

  // 绑定参数
  sqlite3_bind_int64(stmt_get_link_by_id_, 1, id);

  // 执行语句
  int rc = sqlite3_step(stmt_get_link_by_id_);
  bool found = false;

  if (rc == SQLITE_ROW) {
      link.id = id;
      link.short_code = reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_link_by_id_, 0));
      link.long_url = reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_link_by_id_, 1));
      link.custom_alias = sqlite3_column_text(stmt_get_link_by_id_, 2) ? 
          reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_link_by_id_, 2)) : "";

      // 解析created_at
      const char* created_at_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_link_by_id_, 3));
      if (created_at_str) {
          std::tm tm_created = {};
          int year, month, day, hour, minute, second;
          sscanf(created_at_str, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second);
          tm_created.tm_year = year - 1900;
          tm_created.tm_mon = month - 1;
          tm_created.tm_mday = day;
          tm_created.tm_hour = hour;
          tm_created.tm_min = minute;
          tm_created.tm_sec = second;
          link.created_at = std::chrono::system_clock::from_time_t(std::mktime(&tm_created));
      }

      // 解析expire_at
      const char* expire_at_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_link_by_id_, 4));
      if (expire_at_str) {
          std::tm tm_expire = {};
          int year, month, day, hour, minute, second;
          sscanf(expire_at_str, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second);
          tm_expire.tm_year = year - 1900;
          tm_expire.tm_mon = month - 1;
          tm_expire.tm_mday = day;
          tm_expire.tm_hour = hour;
          tm_expire.tm_min = minute;
          tm_expire.tm_sec = second;
          link.expire_at = std::chrono::system_clock::from_time_t(std::mktime(&tm_expire));
      } else {
          link.expire_at = std::chrono::system_clock::time_point();
      }

      link.disabled = sqlite3_column_int(stmt_get_link_by_id_, 5) != 0;
      found = true;
  }

  // 重置语句
  sqlite3_reset(stmt_get_link_by_id_);
  sqlite3_clear_bindings(stmt_get_link_by_id_);

  return found;
 }

 bool SqliteStorage::disableShortLink(int64_t id) {
  if (!db_ || !stmt_disable_link_) {
      return false;
  }

  std::lock_guard<std::mutex> lock(mutex_);

  // 绑定参数
  sqlite3_bind_int64(stmt_disable_link_, 1, id);

  // 执行语句
  int rc = sqlite3_step(stmt_disable_link_);
  bool success = (rc == SQLITE_DONE && sqlite3_changes(db_) > 0);

  if (!success) {
      LOG_ERROR("Cannot disable short link: " + std::string(sqlite3_errmsg(db_)));
  }

  // 重置语句
  sqlite3_reset(stmt_disable_link_);
  sqlite3_clear_bindings(stmt_disable_link_);

  return success;
 }

 bool SqliteStorage::addAccessLog(const model::AccessLog& log) {
  if (!db_ || !stmt_add_access_log_) {
      return false;
  }

  std::lock_guard<std::mutex> lock(mutex_);

  // 绑定参数
  sqlite3_bind_int64(stmt_add_access_log_, 1, log.link_id);
  sqlite3_bind_text(stmt_add_access_log_, 2, log.ip.c_str(), -1, SQLITE_STATIC);

  if (log.user_agent.empty()) {
      sqlite3_bind_null(stmt_add_access_log_, 3);
  } else {
      sqlite3_bind_text(stmt_add_access_log_, 3, log.user_agent.c_str(), -1, SQLITE_STATIC);
  }

  // 执行语句
  int rc = sqlite3_step(stmt_add_access_log_);
  bool success = (rc == SQLITE_DONE);

  if (!success) {
      LOG_ERROR("Cannot add access log: " + std::string(sqlite3_errmsg(db_)));
  }

  // 重置语句
  sqlite3_reset(stmt_add_access_log_);
  sqlite3_clear_bindings(stmt_add_access_log_);

  return success;
 }

 bool SqliteStorage::getLinkStats(int64_t id, model::LinkStats& stats) {
  if (!db_) {
      return false;
  }

  std::lock_guard<std::mutex> lock(mutex_);

  // 获取链接信息
  if (!getShortLinkById(id, stats.link)) {
      return false;
  }

  // 获取访问总数
  sqlite3_bind_int64(stmt_get_link_stats_, 1, id);
  int rc = sqlite3_step(stmt_get_link_stats_);
  if (rc == SQLITE_ROW) {
      stats.total_accesses = sqlite3_column_int(stmt_get_link_stats_, 0);
  } else {
      stats.total_accesses = 0;
  }
  sqlite3_reset(stmt_get_link_stats_);
  sqlite3_clear_bindings(stmt_get_link_stats_);

  // 获取最近20次访问记录
  sqlite3_bind_int64(stmt_get_recent_accesses_, 1, id);
  while ((rc = sqlite3_step(stmt_get_recent_accesses_)) == SQLITE_ROW) {
      model::AccessLog log;
      log.link_id = id;
      log.ip = reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_recent_accesses_, 0));
      log.user_agent = sqlite3_column_text(stmt_get_recent_accesses_, 1) ? 
          reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_recent_accesses_, 1)) : "";

      const char* accessed_at_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt_get_recent_accesses_, 2));
      if (accessed_at_str) {
          std::tm tm_accessed = {};
          int year, month, day, hour, minute, second;
          sscanf(accessed_at_str, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second);
          tm_accessed.tm_year = year - 1900;
          tm_accessed.tm_mon = month - 1;
          tm_accessed.tm_mday = day;
          tm_accessed.tm_hour = hour;
          tm_accessed.tm_min = minute;
          tm_accessed.tm_sec = second;
          log.accessed_at = std::chrono::system_clock::from_time_t(std::mktime(&tm_accessed));
      }

      stats.recent_accesses.push_back(log);
  }
  sqlite3_reset(stmt_get_recent_accesses_);
  sqlite3_clear_bindings(stmt_get_recent_accesses_);

  return true;
 }

} // namespace storage
