cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(GroupShifter VERSION 0.1.10)

option(GROUP_SHIFTER_TESTS "Build standalone remap tests" OFF)
if(GROUP_SHIFTER_TESTS)
    enable_testing()
    add_executable(group-shifter-tests test.cpp)
    add_test(NAME remap COMMAND group-shifter-tests)
    return()
endif()

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
)

if(NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Geode SDK not found")
endif()

add_subdirectory($ENV{GEODE_SDK} geode-sdk)

setup_geode_mod(${PROJECT_NAME} DONT_INSTALL)
