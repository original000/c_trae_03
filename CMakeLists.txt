cmake_minimum_required(VERSION 3.10)
project(MiniRedis)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Include directories
include_directories(src)

# Source files
set(SOURCES
    src/Database.cpp
    src/Command.cpp
    src/AofPersistence.cpp
    src/HttpServer.cpp
    main.cpp
)

# Add executable
add_executable(miniredis ${SOURCES})

# Add test executable
add_executable(test_miniredis test.cpp src/Database.cpp src/Command.cpp src/AofPersistence.cpp)

# Link necessary libraries
if(WIN32)
    target_link_libraries(miniredis ws2_32)
    target_link_libraries(test_miniredis ws2_32)
endif()
