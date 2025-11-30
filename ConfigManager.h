#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <string>
#include <vector>
#include <map>
#include <thread>
#include <mutex>
#include <chrono>
#include <fstream>
#include <ctime>
#include "json.hpp"

using json = nlohmann::json;

class ConfigManager
{
public:
    // 单例模式获取实例
    static ConfigManager& getInstance();

    // 加载配置文件，支持 default.json → dev.json 层级继承
    bool load(const std::string& env = "dev");

    // 类型安全的配置项获取方法
    template<typename T>
    T get(const std::string& path, const T& defaultValue = T()) const;

    // 启动配置文件监听线程
    void startWatch(int intervalSeconds = 5);

    // 停止配置文件监听线程
    void stopWatch();

    // 析构函数
    ~ConfigManager();

private:
    // 私有构造函数，防止外部实例化
    ConfigManager();

    // 禁止拷贝构造和赋值操作
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    // 加载单个配置文件
    bool loadFile(const std::string& filename, json& config);

    // 合并配置，后面的配置会覆盖前面的配置
    void mergeConfig(json& target, const json& source);

    // 监听配置文件变化的线程函数
    void watchThread(int intervalSeconds);

    // 根据路径获取配置值
    const json* getValueByPath(const std::string& path) const;

    // 配置数据
    json m_config;

    // 监听线程
    std::thread* m_watchThread;

    // 线程停止标志
    bool m_stopWatch;

    // 互斥锁，保护配置数据
    mutable std::mutex m_mutex;

    // 配置文件的最后修改时间
    std::map<std::string, std::time_t> m_fileLastModified;
};

// 模板函数的实现
#include "ConfigManager.tpp"

#endif // CONFIGMANAGER_H