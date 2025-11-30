#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <stdexcept>

struct Config {
    int workerId;
    int datacenterId;

    Config() : workerId(0), datacenterId(0) {}

    Config(int workerId, int datacenterId)
        : workerId(workerId), datacenterId(datacenterId) {
        if (workerId < 0 || workerId > 31) {
            throw std::invalid_argument("workerId must be between 0 and 31");
        }
        if (datacenterId < 0 || datacenterId > 31) {
            throw std::invalid_argument("datacenterId must be between 0 and 31");
        }
    }
};

Config loadConfig(const std::string& filename);

#endif // CONFIG_H
