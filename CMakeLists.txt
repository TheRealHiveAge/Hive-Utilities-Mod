cmake_minimum_required(VERSION 3.29)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(geode_mods_workspace VERSION 1.0.0)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Set GEODE_SDK to the SDK directory.")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

add_library(hive_api SHARED src/api/Api.cpp)
target_include_directories(hive_api PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/assets/api.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/logo.png"
    COPYONLY
)
setup_geode_mod(hive_api)

add_subdirectory(hive-utilities)

add_custom_target(hive_packages ALL
    DEPENDS hive_api_PACKAGE hive_utilities_PACKAGE
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_BINARY_DIR}/hivedot.hive-api.geode"
        "${CMAKE_CURRENT_SOURCE_DIR}/hive-api.geode"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_BINARY_DIR}/hive-utilities/local.geode-mods-workspace.geode"
        "${CMAKE_CURRENT_SOURCE_DIR}/hive-utilities.geode"
    VERBATIM
)