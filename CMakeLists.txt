cmake_minimum_required(VERSION 3.15)
project(PocoWebFramework VERSION 1.0.0 LANGUAGES CXX)

# Set C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# Find required packages
find_package(Poco REQUIRED Foundation Net NetSSL Util Data DataSQLite JSON Crypto)
find_package(yaml-cpp REQUIRED)
find_package(GTest REQUIRED)

# Include cpptoml (header-only library)
include_directories(${CMAKE_SOURCE_DIR}/external/cpptoml/include)

# Include RapidCheck
find_package(rapidcheck QUIET)
if(NOT rapidcheck_FOUND)
    message(STATUS "RapidCheck not found via find_package, will use external/rapidcheck")
    add_subdirectory(external/rapidcheck EXCLUDE_FROM_ALL)
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/src)

# Add subdirectories
add_subdirectory(src)
add_subdirectory(tests)
add_subdirectory(examples)

# Enable testing
enable_testing()
