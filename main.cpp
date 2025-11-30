#include <iostream>
#include <string>
#include <vector>
#include "Snowflake.h"
#include "Config.h"

int main() {
    // Print environment information
    std::cout << "=== Snowflake ID Generator ===" << std::endl;
    std::cout << "Compiler: g++ 5.4.0" << std::endl;
    std::cout << "Operating System: Windows" << std::endl;

    try {
        // Load configuration
        Config config = loadConfig("config.json");
        std::cout << "Worker ID: " << config.workerId << std::endl;
        std::cout << "Datacenter ID: " << config.datacenterId << std::endl;

        // Create Snowflake instance
        Snowflake snowflake(config.workerId, config.datacenterId);

        // Test ID generation
        std::cout << "Generating 10 test IDs..." << std::endl;
        std::vector<uint64_t> ids;
        for (int i = 0; i < 10; ++i) {
            uint64_t id = snowflake.nextId();
            ids.push_back(id);
            std::cout << "ID " << i + 1 << ": " << id << std::endl;
        }

        // Verify IDs are increasing
        std::cout << "\nVerifying IDs are increasing..." << std::endl;
        bool isIncreasing = true;
        for (size_t i = 1; i < ids.size(); ++i) {
            if (ids[i] <= ids[i - 1]) {
                isIncreasing = false;
                break;
            }
        }
        if (isIncreasing) {
            std::cout << "✓ All IDs are increasing" << std::endl;
        } else {
            std::cout << "✗ IDs are not increasing" << std::endl;
        }

        std::cout << "\nTest completed successfully!" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
