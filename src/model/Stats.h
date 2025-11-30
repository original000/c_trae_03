#ifndef STATS_H
#define STATS_H

#include <string>
#include <vector>
#include <chrono>
#include "ShortLink.h"

namespace model {

 struct AccessLog {
  int64_t link_id;
  std::string ip;
  std::string user_agent;
  std::chrono::system_clock::time_point accessed_at;
 };

 struct LinkStats {
  ShortLink link;
  int total_accesses;
  std::vector<AccessLog> recent_accesses;
 };

} // namespace model

#endif // STATS_H
