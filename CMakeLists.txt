cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(HiveUtilities VERSION 1.0.0 LANGUAGES CXX)

if(NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK is not set. Install the Geode 6.2.0 SDK and set GEODE_SDK.")
endif()

file(GLOB_RECURSE HIVE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/fresh/src/*.cpp"
)

if(NOT HIVE_SOURCES)
    message(FATAL_ERROR "No Hive Utilities source files found under fresh/src.")
endif()

add_library(${PROJECT_NAME} SHARED ${HIVE_SOURCES})
add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)
setup_geode_mod(${PROJECT_NAME})
