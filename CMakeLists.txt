cmake_minimum_required(VERSION 3.10)
project(VectorDB)

# 设置C++标准为C++14
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 添加编译选项，启用优化和SIMD支持
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=native -mtune=native")
endif()

# 添加可执行文件
add_executable(VectorDB main.cpp VectorDB.cpp)

# 链接必要的库
target_link_libraries(VectorDB m)
