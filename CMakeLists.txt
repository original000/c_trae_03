cmake_minimum_required(VERSION 3.10)
project(shortener)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/src)

# Source files
set(SOURCES
    src/main.cpp
    src/server/HttpServer.cpp
    src/service/ShortenService.cpp
    src/storage/SqliteStorage.cpp
)

# Add executable
add_executable(shortener ${SOURCES})

# Link libraries
find_package(SQLite3 REQUIRED)
target_include_directories(shortener PRIVATE ${SQLite3_INCLUDE_DIRS})
target_link_libraries(shortener PRIVATE ${SQLite3_LIBRARIES})

# Link Windows socket library if on Windows platform
if(WIN32)
    target_link_libraries(shortener PRIVATE ws2_32)
endif()

# Copy cpp-httplib header to include directory
file(DOWNLOAD https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h ${CMAKE_SOURCE_DIR}/src/httplib.h SHOW_PROGRESS)
