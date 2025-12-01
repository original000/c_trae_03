cmake_minimum_required(VERSION 3.0)
project(MemLeakDetector)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加可执行文件
add_executable(MemLeakDetector main.cpp)

# 链接Windows库
target_link_libraries(MemLeakDetector dbghelp)
