cmake_minimum_required(VERSION 3.26)
project(ome_project VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Enforce C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

#Warnings
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wnon-virtual-dtor -Wold-style-cast -Wcast-align -Woverloaded-virtual -Wnull-dereference -Wdouble-promotion -Wformat=2")

#Find conan dependencies
find_package(spdlog REQUIRED)
find_package(tomlplusplus REQUIRED)

# Add core library
add_library(ome_core STATIC
    src/logger.cpp
    src/config.cpp
    src/order_book.cpp
    src/matchingengine.cpp
)
target_include_directories(ome_core PUBLIC include)
target_link_libraries(ome_core PUBLIC spdlog::spdlog tomlplusplus::tomlplusplus)

#main executable
add_executable(ome_engine
    src/main.cpp
)
target_link_libraries(ome_engine PRIVATE ome_core)

# Testing
enable_testing()
add_subdirectory(tests)