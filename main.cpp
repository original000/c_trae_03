#include <iostream>
#include <vector>
#include "ConfigManager.h"

int main()
{
    // 获取ConfigManager实例
    ConfigManager& configManager = ConfigManager::getInstance();

    // 加载配置文件，默认加载default.json和dev.json
    if (!configManager.load("dev"))
    {
        std::cout << "Failed to load config files" << std::endl;
        return 1;
    }

    // 启动配置文件监听，每5秒检查一次
    configManager.startWatch(5);

    std::cout << "ConfigManager started. Press Ctrl+C to exit." << std::endl;
    std::cout << "Try modifying config.json or dev.json and see the changes automatically." << std::endl;

    // 循环获取配置值并打印
    while (true)
    {
        // 获取不同类型的配置值
        int port = configManager.get<int>("server.port", 8080);
        std::string host = configManager.get<std::string>("server.host", "localhost");
        bool debug = configManager.get<bool>("server.debug", false);
        double timeout = configManager.get<double>("server.timeout", 30.0);
        std::vector<std::string> allowedIPs = configManager.get<std::vector<std::string>>("server.allowed_ips", std::vector<std::string>());
        std::vector<int> numbers = configManager.get<std::vector<int>>("app.numbers", std::vector<int>());

        // 打印配置值
        std::cout << "\nCurrent config values:" << std::endl;
        std::cout << "server.port: " << port << std::endl;
        std::cout << "server.host: " << host << std::endl;
        std::cout << "server.debug: " << (debug ? "true" : "false") << std::endl;
        std::cout << "server.timeout: " << timeout << std::endl;
        std::cout << "server.allowed_ips: ";
        for (const auto& ip : allowedIPs)
        {
            std::cout << ip << " ";
        }
        std::cout << std::endl;
        std::cout << "app.numbers: ";
        for (const auto& num : numbers)
        {
            std::cout << num << " ";
        }
        std::cout << std::endl;

        // 等待5秒
        std::this_thread::sleep_for(std::chrono::seconds(5));
    }

    // 停止监听
    configManager.stopWatch();

    return 0;
}