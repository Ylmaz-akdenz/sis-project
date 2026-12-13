cmake_minimum_required(VERSION 3.16)
project(sis VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# libpqxx (C++ client for PostgreSQL) is found through pkg-config
find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

add_executable(sis src/main.cpp src/db.cpp src/validator.cpp src/options.cpp src/logger.cpp)
target_include_directories(sis PRIVATE include)
target_compile_options(sis PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(sis PRIVATE PkgConfig::PQXX)

# Unit tests, only built with -DBUILD_TESTS=ON
option(BUILD_TESTS "Build the unit tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
    add_executable(unit_tests tests/test_validator.cpp tests/test_options.cpp src/validator.cpp src/options.cpp)
    target_include_directories(unit_tests PRIVATE include)
    target_link_libraries(unit_tests PRIVATE GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(unit_tests)
endif()
