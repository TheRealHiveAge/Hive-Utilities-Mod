cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(HiveUtilities VERSION 3.10.0 LANGUAGES CXX)

if(NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK is not set. Hive Utilities v3 requires Geode SDK 6.2.0.")
endif()

file(GLOB_RECURSE HIVE_V3_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/hive-v3/src/*.cpp"
)
if(NOT HIVE_V3_SOURCES)
    message(FATAL_ERROR "No Hive Utilities v3 source files found in hive-v3/src.")
endif()

add_library(${PROJECT_NAME} SHARED ${HIVE_V3_SOURCES})
add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)
setup_geode_mod(${PROJECT_NAME})
