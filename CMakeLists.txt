cmake_minimum_required(VERSION 3.10)
project(StreamParser)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(StreamParser main.cpp)

# Set compiler flags for MinGW
target_compile_options(StreamParser PRIVATE -Wall -Wextra -O2 -std=c++14 -Wno-strict-aliasing)
