cmake_minimum_required(VERSION 3.0)
project(CoroutineScheduler)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(coroutine_test main.cpp Coroutine.cpp Coroutine.h)

# 链接Windows系统库
target_link_libraries(coroutine_test PRIVATE kernel32)
