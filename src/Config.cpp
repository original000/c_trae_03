#include "Config.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

// 简单的JSON解析函数，用于读取workerId和datacenterId
Config loadConfig(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open config file: " + filename);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();

    // 查找workerId
    size_t workerIdPos = content.find("workerId");
    if (workerIdPos == std::string::npos) {
        throw std::runtime_error("workerId not found in config file");
    }
    size_t colonPos = content.find(":", workerIdPos);
    if (colonPos == std::string::npos) {
        throw std::runtime_error("Invalid workerId format in config file");
    }
    size_t commaPos = content.find(",", colonPos);
    if (commaPos == std::string::npos) {
        commaPos = content.find("}", colonPos);
    }
    std::string workerIdStr = content.substr(colonPos + 1, commaPos - colonPos - 1);
    int workerId = std::stoi(workerIdStr);

    // 查找datacenterId
    size_t datacenterIdPos = content.find("datacenterId");
    if (datacenterIdPos == std::string::npos) {
        throw std::runtime_error("datacenterId not found in config file");
    }
    colonPos = content.find(":", datacenterIdPos);
    if (colonPos == std::string::npos) {
        throw std::runtime_error("Invalid datacenterId format in config file");
    }
    commaPos = content.find(",", colonPos);
    if (commaPos == std::string::npos) {
        commaPos = content.find("}", colonPos);
    }
    std::string datacenterIdStr = content.substr(colonPos + 1, commaPos - colonPos - 1);
    int datacenterId = std::stoi(datacenterIdStr);

    return Config(workerId, datacenterId);
}
