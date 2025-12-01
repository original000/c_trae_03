cmake_minimum_required(VERSION 3.10)
project(IntegerCodec)

# Set C++ standard to C++14
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Add executable target
add_executable(IntegerCodec main.cpp IntegerCodec.cpp)

# Include header files
target_include_directories(IntegerCodec PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
