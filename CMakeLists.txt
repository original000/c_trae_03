cmake_minimum_required(VERSION 3.10)
project(threadpool)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 添加编译选项
if (MSVC)
    # MSVC 编译器选项
    add_compile_options(/W4 /WX)
else()
    # GCC/Clang 编译器选项
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# 查找线程库
find_package(Threads REQUIRED)

# 添加可执行文件
add_executable(threadpool main.cpp ThreadPool.cpp)

# 链接线程库
target_link_libraries(threadpool PRIVATE Threads::Threads)
