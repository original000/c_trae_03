#ifndef CONFIGMANAGER_TPP
#define CONFIGMANAGER_TPP

#include "ConfigManager.h"

// 模板函数：根据路径获取配置值
// 支持 int/double/string/bool/vector 类型

// 通用模板（默认情况）
template<typename T>
inline T ConfigManager::get(const std::string& path, const T& defaultValue) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const json* value = getValueByPath(path);
    if (value != nullptr && !value->is_null())
    {
        // 尝试转换为目标类型
        try
        {
            // 这里需要根据实际情况进行类型转换
            // 由于是通用模板，可能需要用户自己实现或特化
            throw std::runtime_error("Type not supported");
        }
        catch (const std::exception& e)
        {
            // 转换失败，返回默认值
            return defaultValue;
        }
    }
    return defaultValue;
}

// int 类型特化
template<> 
inline int ConfigManager::get<int>(const std::string& path, const int& defaultValue) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const json* value = getValueByPath(path);
    if (value != nullptr && !value->is_null())
    {
        if (value->is_number())
        {
            return static_cast<int>(value->get_number());
        }
        else if (value->is_string())
        {
            try
            {
                return std::stoi(value->get_string());
            }
            catch (...)
            {
                // 转换失败，返回默认值
            }
        }
    }
    return defaultValue;
}

// double 类型特化
template<> 
inline double ConfigManager::get<double>(const std::string& path, const double& defaultValue) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const json* value = getValueByPath(path);
    if (value != nullptr && !value->is_null())
    {
        if (value->is_number())
        {
            return value->get_number();
        }
        else if (value->is_string())
        {
            try
            {
                return std::stod(value->get_string());
            }
            catch (...)
            {
                // 转换失败，返回默认值
            }
        }
    }
    return defaultValue;
}

// string 类型特化
template<> 
inline std::string ConfigManager::get<std::string>(const std::string& path, const std::string& defaultValue) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const json* value = getValueByPath(path);
    if (value != nullptr && !value->is_null())
    {
        if (value->is_string())
        {
            return value->get_string();
        }
        else if (value->is_number())
        {
            return std::to_string(value->get_number());
        }
        else if (value->is_boolean())
        {
            return value->get_bool() ? "true" : "false";
        }
        else if (value->is_array())
        {
            return value->dump();
        }
        else if (value->is_object())
        {
            return value->dump();
        }
    }
    return defaultValue;
}

// bool 类型特化
template<> 
inline bool ConfigManager::get<bool>(const std::string& path, const bool& defaultValue) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const json* value = getValueByPath(path);
    if (value != nullptr && !value->is_null())
    {
        if (value->is_boolean())
        {
            return value->get_bool();
        }
        else if (value->is_number())
        {
            double num = value->get_number();
            return num != 0.0;
        }
        else if (value->is_string())
        {
            std::string str = value->get_string();
            std::transform(str.begin(), str.end(), str.begin(), ::tolower);
            if (str == "true" || str == "1" || str == "yes" || str == "on")
            {
                return true;
            }
            else if (str == "false" || str == "0" || str == "no" || str == "off")
            {
                return false;
            }
        }
    }
    return defaultValue;
}

// vector<int> 类型特化
template<> 
inline std::vector<int> ConfigManager::get<std::vector<int>>(const std::string& path, const std::vector<int>& defaultValue) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const json* value = getValueByPath(path);
    if (value != nullptr && !value->is_null() && value->is_array())
    {
        std::vector<int> result;
        const std::vector<json>& arr = value->get_array();
        for (const json& elem : arr)
        {
            if (elem.is_number())
            {
                result.push_back(static_cast<int>(elem.get_number()));
            }
            else if (elem.is_string())
            {
                try
                {
                    result.push_back(std::stoi(elem.get_string()));
                }
                catch (...)
                {
                    // 转换失败，跳过该元素
                }
            }
        }
        return result;
    }
    return defaultValue;
}

// vector<double> 类型特化
template<> 
inline std::vector<double> ConfigManager::get<std::vector<double>>(const std::string& path, const std::vector<double>& defaultValue) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const json* value = getValueByPath(path);
    if (value != nullptr && !value->is_null() && value->is_array())
    {
        std::vector<double> result;
        const std::vector<json>& arr = value->get_array();
        for (const json& elem : arr)
        {
            if (elem.is_number())
            {
                result.push_back(elem.get_number());
            }
            else if (elem.is_string())
            {
                try
                {
                    result.push_back(std::stod(elem.get_string()));
                }
                catch (...)
                {
                    // 转换失败，跳过该元素
                }
            }
        }
        return result;
    }
    return defaultValue;
}

// vector<string> 类型特化
template<> 
inline std::vector<std::string> ConfigManager::get<std::vector<std::string>>(const std::string& path, const std::vector<std::string>& defaultValue) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const json* value = getValueByPath(path);
    if (value != nullptr && !value->is_null() && value->is_array())
    {
        std::vector<std::string> result;
        const std::vector<json>& arr = value->get_array();
        for (const json& elem : arr)
        {
            if (elem.is_string())
            {
                result.push_back(elem.get_string());
            }
            else if (elem.is_number())
            {
                result.push_back(std::to_string(elem.get_number()));
            }
            else if (elem.is_boolean())
            {
                result.push_back(elem.get_bool() ? "true" : "false");
            }
            else if (elem.is_array() || elem.is_object())
            {
                result.push_back(elem.dump());
            }
        }
        return result;
    }
    return defaultValue;
}

// 根据路径获取配置值
inline const json* ConfigManager::getValueByPath(const std::string& path) const
{
    if (path.empty() || m_config.is_null())
    {
        return nullptr;
    }

    const json* current = &m_config;
    std::string currentPath = path;

    while (!currentPath.empty())
    {
        size_t dotPos = currentPath.find('.');
        std::string key = currentPath.substr(0, dotPos);

        // 检查是否是数组索引
        if (key.front() == '[' && key.back() == ']')
        {
            try
            {
                std::string indexStr = key.substr(1, key.size() - 2);
                size_t index = std::stoul(indexStr);
                if (current->is_array() && index < current->size())
                {
                    current = &(*current)[index];
                }
                else
                {
                    return nullptr;
                }
            }
            catch (...)
            {
                return nullptr;
            }
        }
        else
        {
            // 是对象键
            if (current->is_object())
            {
                try
                {
                    current = &(*current)[key];
                }
                catch (const std::runtime_error&)
                {
                    return nullptr;
                }
            }
            else
            {
                return nullptr;
            }
        }

        // 处理剩余路径
        if (dotPos == std::string::npos)
        {
            break;
        }
        currentPath = currentPath.substr(dotPos + 1);
    }

    return current;
}

#endif // CONFIGMANAGER_TPP