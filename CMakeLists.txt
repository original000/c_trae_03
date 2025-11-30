cmake_minimum_required(VERSION 3.10)
project(AsyncLogger)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 检测g++版本
execute_process(
    COMMAND g++ --version
    OUTPUT_VARIABLE GPP_VERSION
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
message(STATUS "g++ version: ${GPP_VERSION}")

# 包含头文件目录
include_directories(${PROJECT_SOURCE_DIR})

# 源文件
set(SOURCES
    AsyncLogger.cpp
    LogFile.cpp
    main.cpp
)

# 生成可执行文件
add_executable(AsyncLogger ${SOURCES})

# 链接线程库
find_package(Threads REQUIRED)
target_link_libraries(AsyncLogger Threads::Threads)

# 添加编译选项
if(MSVC)
    target_compile_options(AsyncLogger PRIVATE /W4)
else()
    target_compile_options(AsyncLogger PRIVATE -Wall -Wextra -Wpedantic)
endif()
