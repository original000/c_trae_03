#include "ConfigManager.h"
#include <iostream>
#include <algorithm>
#include <sys/stat.h>

// 单例模式获取实例
ConfigManager& ConfigManager::getInstance()
{
    static ConfigManager instance;
    return instance;
}

// 私有构造函数
ConfigManager::ConfigManager() : m_watchThread(nullptr), m_stopWatch(false)
{
}

// 析构函数
ConfigManager::~ConfigManager()
{
    stopWatch();
}

// 加载配置文件，支持 default.json → dev.json 层级继承
bool ConfigManager::load(const std::string& env)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    // 清空当前配置
    m_config = json(nullptr);
    m_fileLastModified.clear();

    // 加载默认配置文件
    json defaultConfig;
    if (loadFile("default.json", defaultConfig))
    {
        m_config = defaultConfig;
    }

    // 加载环境配置文件
    std::string envFilename = env + ".json";
    json envConfig;
    if (loadFile(envFilename, envConfig))
    {
        // 合并配置，环境配置会覆盖默认配置
        mergeConfig(m_config, envConfig);
    }

    return !m_config.is_null();
}

// 加载单个配置文件
bool ConfigManager::loadFile(const std::string& filename, json& config)
{
    try
    {
        std::ifstream file(filename);
        if (file.is_open())
        {
            std::stringstream buffer;
            buffer << file.rdbuf();
            file.close();
            config = json::parse(buffer.str());

            // 记录文件的最后修改时间
            struct stat fileStat;
            if (stat(filename.c_str(), &fileStat) == 0)
            {
                m_fileLastModified[filename] = fileStat.st_mtime;
            }

            std::cout << "Successfully loaded config file: " << filename << std::endl;
            return true;
        }
        else
        {
            std::cout << "Warning: Config file not found: " << filename << std::endl;
            return false;
        }
    }
    catch (const std::exception& e)
    {
        std::cout << "Error loading config file " << filename << ": " << e.what() << std::endl;
        return false;
    }
}

// 合并配置，后面的配置会覆盖前面的配置
void ConfigManager::mergeConfig(json& target, const json& source)
{
    if (target.is_object() && source.is_object())
    {
        const std::map<std::string, json>& sourceObj = source.get_object();
        for (auto it = sourceObj.begin(); it != sourceObj.end(); ++it)
        {
            const std::string& key = it->first;
            const json& value = it->second;
            try
            {
                // 检查target中是否存在key且都是对象
                if (target[key].is_object() && value.is_object())
                {
                    // 递归合并对象
                    mergeConfig(target[key], value);
                }
                else
                {
                    // 覆盖值
                    target[key] = value;
                }
            }
            catch (const std::runtime_error&)
            {
                // key不存在，直接设置
                target[key] = value;
            }
        }
    }
    else if (target.is_array() && source.is_array())
    {
        // 数组直接覆盖
        target = source;
    }
    else
    {
        // 其他类型直接覆盖
        target = source;
    }
}

// 启动配置文件监听线程
void ConfigManager::startWatch(int intervalSeconds)
{
    if (m_watchThread == nullptr)
    {
        m_stopWatch = false;
        m_watchThread = new std::thread(&ConfigManager::watchThread, this, intervalSeconds);
    }
}

// 停止配置文件监听线程
void ConfigManager::stopWatch()
{
    if (m_watchThread != nullptr)
    {
        m_stopWatch = true;
        if (m_watchThread->joinable())
        {
            m_watchThread->join();
        }
        delete m_watchThread;
        m_watchThread = nullptr;
    }
}

// 监听配置文件变化的线程函数
void ConfigManager::watchThread(int intervalSeconds)
{
    while (!m_stopWatch)
    {
        bool configChanged = false;

        // 检查所有配置文件的最后修改时间
        for (std::map<std::string, std::time_t>::iterator it = m_fileLastModified.begin(); it != m_fileLastModified.end(); ++it)
        {
            const std::string& filename = it->first;
            std::time_t lastModified = it->second;
            try
            {
                struct stat fileStat;
                if (stat(filename.c_str(), &fileStat) == 0)
                {
                    std::time_t currentModified = fileStat.st_mtime;
                    if (currentModified != lastModified)
                    {
                        std::cout << "Config file changed: " << filename << std::endl;
                        configChanged = true;
                        break;
                    }
                }
            }
            catch (const std::exception& e)
            {
                std::cout << "Error checking config file " << filename << ": " << e.what() << std::endl;
            }
        }

        // 如果配置文件有变化，重新加载配置
        if (configChanged)
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            json newConfig;

            // 重新加载默认配置
            json defaultConfig;
            if (loadFile("default.json", defaultConfig))
            {
                newConfig = defaultConfig;
            }

            // 重新加载环境配置
            for (std::map<std::string, std::time_t>::iterator it = m_fileLastModified.begin(); it != m_fileLastModified.end(); ++it)
            {
                const std::string& filename = it->first;
                if (filename != "default.json")
                {
                    json envConfig;
                    if (loadFile(filename, envConfig))
                    {
                        mergeConfig(newConfig, envConfig);
                    }
                }
            }

            // 更新配置
            m_config = newConfig;
            std::cout << "Config reloaded successfully" << std::endl;
        }

        // 等待指定的时间间隔
        std::this_thread::sleep_for(std::chrono::seconds(intervalSeconds));
    }
}

