cmake_minimum_required(VERSION 3.10)
project(ObjectPoolDemo)

# 设置C++标准为C++14
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 添加可执行文件
add_executable(ObjectPoolDemo main.cpp)

# 链接必要的库
if(WIN32)
    target_link_libraries(ObjectPoolDemo PRIVATE pthread)
endif()
