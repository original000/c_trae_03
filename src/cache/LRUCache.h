#ifndef LRU_CACHE_H
#define LRU_CACHE_H

#include <list>
#include <unordered_map>
#include <mutex>
#include <stdexcept>

namespace cache {

 template <typename K, typename V>
 class LRUCache {
 public:
  explicit LRUCache(size_t capacity)
      : capacity_(capacity) {
  }

  void put(const K& key, const V& value) {
      std::lock_guard<std::mutex> lock(mutex_);

      auto it = map_.find(key);
      if (it != map_.end()) {
          list_.erase(it->second);
          map_.erase(it);
      }

      if (list_.size() >= capacity_) {
          auto last = list_.back();
          list_.pop_back();
          map_.erase(last.first);
      }

      list_.push_front({key, value});
      map_[key] = list_.begin();
  }

  bool get(const K& key, V& value) {
      std::lock_guard<std::mutex> lock(mutex_);

      auto it = map_.find(key);
      if (it == map_.end()) {
          return false;
      }

      list_.splice(list_.begin(), list_, it->second);
      value = it->second->second;
      return true;
  }

  void remove(const K& key) {
      std::lock_guard<std::mutex> lock(mutex_);

      auto it = map_.find(key);
      if (it != map_.end()) {
          list_.erase(it->second);
          map_.erase(it);
      }
  }

  size_t size() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return list_.size();
  }

 private:
  size_t capacity_;
  std::list<std::pair<K, V>> list_;
  std::unordered_map<K, typename std::list<std::pair<K, V>>::iterator> map_;
  mutable std::mutex mutex_;
 };

} // namespace cache

#endif // LRU_CACHE_H
