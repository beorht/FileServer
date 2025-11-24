# CMakeLists.txt
cmake_minimum_required(VERSION 3.10)
project(CloudFileServer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(SQLite3 REQUIRED)
find_package(OpenSSL REQUIRED)

# Crow header-only library
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/main.cpp
)

# Create executable
add_executable(cloud_server ${SOURCES})

# Link libraries
target_link_libraries(cloud_server PRIVATE
    SQLite3::SQLite3
    OpenSSL::SSL
    OpenSSL::Crypto
    pthread
)

# Include directories
target_include_directories(cloud_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Installation
install(TARGETS cloud_server DESTINATION bin)
install(DIRECTORY frontend/ DESTINATION share/cloud_server/frontend)