#ifndef SHORT_LINK_H
#define SHORT_LINK_H

#include <string>
#include <chrono>

namespace model {

 struct ShortLink {
  int64_t id;
  std::string short_code;
  std::string long_url;
  std::string custom_alias;
  std::chrono::system_clock::time_point created_at;
  std::chrono::system_clock::time_point expire_at;
  bool disabled;
 };

} // namespace model

#endif // SHORT_LINK_H
