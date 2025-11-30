cmake_minimum_required(VERSION 3.10)
project(SnowflakeIdGenerator)

# Set C++ standard
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Check operating system
if(WIN32)
    add_definitions(-DWIN32)
elseif(UNIX)
    add_definitions(-DUNIX)
endif()

# Find Google Test (commented out for now)
# find_package(GTest REQUIRED)
# include_directories(${GTEST_INCLUDE_DIRS})

# cpp-httplib is not used for now (commented out)
# find_path(HTTPLIB_INCLUDE_DIR httplib.h)
# if(NOT HTTPLIB_INCLUDE_DIR)
#     message(FATAL_ERROR "cpp-httplib not found. Please install it first.")
# endif()
# include_directories(${HTTPLIB_INCLUDE_DIR})

# Include src directory
include_directories(src)

# Source files
set(SOURCES
    src/Snowflake.cpp
    src/Config.cpp
    main.cpp
)

# Create executable
add_executable(snowflake_server ${SOURCES})

# Test files (commented out for now)
# set(TEST_SOURCES
#     src/Snowflake.cpp
#     src/Config.cpp
#     test/SnowflakeTest.cpp
# )

# Create test executable (commented out for now)
# add_executable(snowflake_test ${TEST_SOURCES})
# target_link_libraries(snowflake_test ${GTEST_BOTH_LIBRARIES} pthread)

# Add tests (commented out for now)
# enable_testing()
# add_test(NAME SnowflakeTest COMMAND snowflake_test)
